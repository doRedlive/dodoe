Object / Asset / C# 桥接体系收敛整改方案
状态： Draft
日期： 2026-08-10
范围： Dodoe runtime、资源系统、脚本绑定和场景序列化
1. 结论与目标
当前工程同时存在两条彼此绕开的资源路径：
1. Object -> InstanceID -> C# Object wrapper：已经用于 Texture2D、Sprite 和 PPtr<T>。
2. Asset / AssetManager / AssetHandle<T>：负责资产扫描、导入元数据、依赖和 TextureAsset、SpriteAsset、MeshAsset 等资产记录。
两者目前没有形成所有权和加载关系。C# Resources.Load<T> 直接调用 TextureManager / SpriteLoader，绕过 AssetManager；因此导入设置、稳定资产身份、热重载和更多资产类型都无法自然进入 C# 的 Object 引用体系。
整改目标是保留 Object，但将其严格定位为 native 拥有、已加载、可被 C# 引用的运行时对象；Asset 则保持为 磁盘资产及其导入元数据的唯一真相来源。
源文件 / .meta / 导入设置
          │
          ▼
AssetManager ── Asset（稳定 AssetId、依赖、导入设置）
          │ LoadRuntime<T>
          ▼
Object（native 运行时 Texture2D / Sprite / Material / Mesh ...）
          │ ObjectID（持久身份）
          ├──────────► PPtr<T>（仅序列化/解析输入）
          │                 │ RuntimeReferenceResolver（系统启动/更新前）
          │                 ▼
          │            ObjectHandle（运行时缓存访问）
          └──────────► C# Object wrapper（InstanceID + generation，后续统一句柄）
本方案不要求 Entity、GameObject、Component、System 或 Behaviour 继承 Object。它们分别是世界句柄、托管视图或 ECS 数据，不具有独立、共享的 native 资源生命周期。
2. 当前状态与问题
区域
当前实现
问题
native Object
Object 用 InstanceID -> Object*、ObjectID -> InstanceID 注册和查找；generation 随实例销毁更新。ObjectHandle 已扩展为共享可失效控制块，命中时缓存 Object*，缓存缺失时按 InstanceID + generation 回查。
ObjectHandle 当前尚未接入 PPtr、组件运行时绑定或 run_system；注册表仍不拥有对象，资源 owner 与卸载策略仍需统一。
C# Object
GreenCake.Object 缓存 InstanceID -> wrapper，并持有 Generation；IsValid 调 native Object::isAlive(instanceID, generation)，校验结果按 epoch 缓存。
C# 侧尚未改为直接传递 ObjectHandle；epoch 内销毁可能导致 IsValid 暂时返回旧结果。
C# Resources
按 typeof(T) 手写分支，直接 native load texture/sprite
不通用，绕过 AssetManager，路径通常被解析为绝对路径。
Object 引用
PPtr<T> 序列化 ObjectID（兼容旧 FileID/path 格式）；内存中仍保存 ObjectID 与可选 InstanceID。
get() 只查对象表，不触发加载；部分 run_system 仍自行 loadObject，且此前存在把解析结果回写组件 PPtr 的分散逻辑。目标是 PPtr 只作为持久引用/解析输入，系统消费独立的运行时 ObjectHandle。
Asset 系统
Asset 与 TextureAsset、SpriteAsset 等不继承 Object
合理的层次，但尚未产出或管理对应 Object；TextureAsset::m_gpu_texture 当前没有赋值点。
组件桥接
生成器可把 PPtr<T> 字段转换成 C# Object wrapper
实际组件只有 PPtr<Sprite>；生成器中还有针对 PPtr<Texture> 的过时特判，实际纹理类型是 Texture2D。
3. 目标模型与硬性约束
3.1 类型边界
类型
身份 / 生命周期
是否继承 Object
Texture2D、TextureCubemap、Sprite、Mesh、Material、Shader、AnimationClip、AudioClip
native 独立实例，可共享、缓存、被 C# 和组件引用
是
TextureAsset、SpriteAsset、MeshAsset 等
磁盘资产记录、导入数据、依赖和 stable AssetId
否
Entity、GameObject、Component
World/Scene 生命周期或 ECS 存储中的数据
否
帧内 RenderGraph handle、CommandContext
帧内临时资源
否
Object 不能成为 C# 侧的万物基类。一个类型只有同时满足以下条件才进入该体系：
1. native 端拥有其实际生命周期；
2. 它有独立、可共享的运行时身份；
3. 它需要作为引用穿过 C++ / C# 或存入 PPtr<T>；
4. 它不是 ECS 组件数据或帧临时对象。
3.2 身份模型
- AssetId：持久且稳定的资产 GUID；创建 .meta 时生成，文件移动或改名不变。
- InstanceID：一次进程运行中已加载 Object 的短生命周期 ID；只用于 native/C# 调用，不能作为序列化主键。
- generation：随 InstanceID 返回和校验，防止 ID 重用或 native 销毁后 C# wrapper 误认新对象。
- PPtr<T>：持久化 AssetId（以及需要时的 subObjectId）；不持久化 InstanceID。它可以为空，且在资源未加载时仍是合法引用。
现有 JSON 中的 { file_id: { path, file_uuid }, uuid } 必须继续可读。迁移后保存新格式，例如：
{
  "asset_id": "9d914c...",
  "sub_object_id": "main",
  "legacy_path": "optional during migration"
}
加载旧格式时，优先由旧 file_uuid 映射 AssetId；仅在缺少 UUID 时以 path 查找并输出一次可定位的迁移告警。保存时统一写新格式。
4. 运行时加载与引用契约
4.1 Asset 到 Object
AssetManager 新增或统一下面的职责：
template<class TObject>
TObject* AssetManager::loadRuntimeObject(AssetId asset_id);

template<class TObject>
TObject* AssetManager::loadRuntimeObjectByPath(const String& path);
- 检查 Asset 类型与 TObject 的匹配；不匹配时返回明确错误，不能 static_cast 后继续运行。
- 同一 (AssetId, RuntimeObjectType, subObjectId) 在一个运行时只创建一个 cached Object。
- TextureAsset 加载时读取导入设置、创建并登记 Texture2D，并将 m_gpu_texture 设为该对象。
- SpriteAsset 加载时解析其源 TextureAsset，创建/获取 Sprite；像素密度、pivot、slice 从 SpriteAsset 而非 SpriteLoader 的硬编码默认值生成。
- Resources.Load<T> 只能调用这条路径；不再直接绕过 AssetManager 调 Texture2D::Load 或 SpriteLoader::Load。
TextureManager 可继续负责 GPU 资源创建和缓存，但它不再以原始路径作为对外资产加载 API；其输入应来自 AssetManager 已解析的资产身份和导入数据。
4.2 PPtr
保留“不隐式 I/O”的语义。PPtr 持有持久 ObjectID；解析/加载只允许在 RuntimeReferenceResolver 或明确的非 system 边界执行，不能从 run_system 的热路径触发。

目标 API 可区分：
T* PPtr<T>::getLoaded() const;          // 仅查当前已加载对象，不触发加载
T* ResourceResolver::load(const PPtr<T>&); // 明确的加载边界，随后绑定 ObjectHandle
bool PPtr<T>::isAssigned() const;       // 是否有资产引用，不代表已加载

- system 获得资源后只使用已绑定的 ObjectHandle；缺失引用由准备阶段产生状态/诊断，不在 update 中同步 loadObject。
- PPtr/ObjectID 的序列化不包含 InstanceID、generation、Object* 或控制块。
- PPtr<T>(Object*) 必须校验运行时类型；错误类型不得只靠 static_cast 存入。
- 删除 SpriteRenderer 等 system 中按需补载及把解析结果写回 PPtr 的逻辑。
4.3 Object 生命周期与 C# 有效性
native 已有 InstanceID、generation 和 `Object::isAlive(id, generation)`；C# `Object` 也保存这两个值并通过 native 校验，但结果按 epoch 缓存。C# wrapper 生命周期、销毁通知和缓存清理仍需单独完善。

native `ObjectHandle` 现已扩展为持有共享控制块：控制块缓存 `Object*`，对象销毁时清空该指针；复制出的 handle 共享同一失效状态。缓存缺失时按 InstanceID + generation 回查。它不拥有 Object，也不替代持久 ObjectID。

当前 ObjectHandle 还未接入 C# wrapper、PPtr 或 run_system。对象销毁时的通知、C# 缓存立即清理、卸载顺序仍属于后续工作；不能把现有控制块误当成对象所有权或并发访问租约。

4.4 PPtr 与 ObjectHandle 的运行时分层方案

目标：PPtr 只承载可序列化的资源身份；资源解析阶段把引用绑定为 ObjectHandle；进入 run_system 后，系统只消费已解析 handle，不在 tick 中查资源、同步加载或把解析结果回写原 PPtr。

理由：
- PPtr 的 ObjectID 是持久身份，资源未加载时仍然有效；不能用进程内指针/InstanceID 替代它。
- 资源是否已加载、当前 Object* 是什么，是运行时状态，不应通过改写组件的持久引用表达。
- 现在不同 system 各自 get/loadObject/回写，造成资源加载时机和失败处理散落；同步 loadObject 还可能把 I/O 放进帧更新路径。
- ObjectHandle 的共享控制块可让热路径读取缓存 Object*，对象销毁时所有 handle 副本共同失效；命中不查全局 map。generation 用于 fallback 查表时校验实例身份，不是缓存本身。

目标数据流：
```text
场景/Prefab 序列化：PPtr<T> → 只保存 ObjectID
反序列化 + Prefab 展开 + overrides 完成
    → RuntimeReferenceResolver 读取 PPtr/ObjectID
    → ResourceManager 按策略查找/加载
    → 生成非序列化 ObjectHandle 绑定
    → run_system 只读取绑定后的 ObjectHandle
```

运行时 handle 必须与持久 PPtr 分开保存。V1 推荐把 transient binding 紧邻对应组件字段存放，而不是每帧再通过全局 sidecar map 查一次；例如：
```cpp
PPtr<Mesh> mesh;                    // 持久引用，参与序列化
ObjectID mesh_binding_source;       // runtime-only，记录上次绑定的源 ID
ObjectHandle mesh_handle;           // runtime-only，system 实际使用
```

第一批按已知资源字段显式建立非序列化绑定（例如 MeshRenderer 的 mesh/skeleton/material、SpriteRenderer 的 sprite、AudioSource 的 clip）；数组引用维护与元素身份对应的 handle 列表。不要把 ObjectHandle 加入 META/Serializer，也不要让序列化 schema 写入 InstanceID、generation 或缓存指针。绑定还应记录其来源 ObjectID，防止脚本/编辑器改变 PPtr 后误用旧 handle。ObjectHandle 目前返回基类 `Object*`；系统迁移前应提供类型安全的 `getAs<T>()`（或等价绑定类型），不能对任意资源直接无检查 static_cast。

生命周期约束：
1. 解析边界在场景组件、Prefab 实例和 overrides 都已构造后，系统启动/更新之前。异步场景提交也走同一 resolver。
2. PPtr 改值、组件新增或资源重载时，使对应绑定失效；在下一个系统执行前的安全准备点重新绑定。生成的脚本 setter 和原生 setter 必须通知绑定层。过渡期可比较绑定来源 ObjectID，不能在 run_system 内补加载。
3. ObjectHandle 不拥有 Object。资源 manager/类型缓存仍是 owner；卸载时先阻止系统使用并使 handle 失效，再释放对象。若销毁可与 system 并发，当前 atomic 指针不构成生命周期租约；必须使用帧边界卸载或另加 pin/read-lease。
4. 句柄失效不自动换绑到同一资源的新实例。新实例须由持有持久 ObjectID 的 resolver 重新解析并产生新 handle。
5. 嵌套依赖必须纳入解析策略：AnimatorController → Clips → 帧纹理，Mesh → Materials/Skeleton，Tilemap → Tilesets/atlas。不能只绑定组件表面的 PPtr。
6. Animator 帧切换是运行时状态变化，不应覆盖持久 `SpriteRendererComponent.sprite`；应由动画系统给渲染系统提供独立的当前帧 Sprite handle/override。

分阶段迁移：
- A. 先为 ObjectHandle 加生命周期测试：拷贝 handle 后销毁对象，所有副本都失效；缓存命中不走 registry；identity-only handle fallback 必须校验 generation。当前底层控制块已实现，尚未被系统使用。
- B. 选 SpriteRenderer 或 AudioSource 做单系统试点：增加非序列化 runtime binding，在场景/Prefab 完成反序列化后建立；系统从 handle 取对象，不再执行 loadObject 或回写 PPtr。
- C. 明确引用变更契约：把脚本生成 setter、编辑器/native setter 改为使 binding 失效；组件新增、场景异步提交、资源 unload/reload 都纳入同一安全准备点。
- D. 按 Mesh/Animator/Tilemap/Foliage/Decal/SkyLight/UI 逐个迁移，并处理嵌套依赖和数组引用；Animator 帧 sprite 使用 transient override。
- E. 删除 run_system 中的 PPtr 查找/同步 loadObject 和解析缓存回写；保留资源准备阶段的加载与诊断。最后再评估 C# cache 是否改用完整 ObjectHandle，以及资源 pin/并发卸载策略。

验收重点：组件/场景序列化只包含 ObjectID；反序列化后系统启动前绑定成功；tick 热路径不调用资源加载 API、不写回 PPtr；对象销毁后所有 handle 副本失效；引用运行时变更会在系统再次执行前刷新；卸载/重载不让旧 handle 指向新对象。性能测试应区分 handle 缓存命中与 registry fallback，不以单纯减少源码中的 `get()` 调用作为验收。
5. C# 桥接设计
5.1 统一装箱工厂
替换 Object.CreateManagedWrapper 中的手写 switch。native 注册可公开的 Object 类型及其 stable type key，C# 在启动时注册 factory：
Object.RegisterFactory("Texture2D", handle => new Texture(handle));
Object.RegisterFactory("TextureCubemap", handle => new TextureCubemap(handle));
Object.RegisterFactory("Sprite", handle => new Sprite(handle));
第一阶段可保留 switch 作为 fallback，但新类型必须通过注册表接入，不能继续增加 Resources.Load 的 if (typeof(T) == ...) 分支。
5.2 Resource API
目标 API：
public static T? Load<T>(string path) where T : Object;
public static T? Load<T>(AssetId assetId) where T : Object;
public static T? Find<T>(AssetId assetId) where T : Object; // 不触发加载
- path 仅在边界处解析成 AssetId；C# 不把绝对路径作为对象身份或场景序列化值。
- 为 TextureCubemap 添加 C# wrapper；后续 Object 子类按同一机制注册。
- 第一批至少暴露通用只读数据：Name、AssetId、IsValid、实际类型；具体资源的属性和变更接口按类型新增。
5.3 组件生成代码
保持 PPtr<T> ↔ T : Object 的生成规则，但生成器需：
1. 从 PPtr<T> 生成实际对应的 C# 类型；
2. 在 native setter 做对象类型校验，并使对应 runtime binding 失效；
3. 删除 PPtr<Texture> 特判，通用地传递持久 ObjectID，并由 resolver 重建 ObjectHandle；
4. 对 null、未加载、失效 handle 分别生成正确行为；
5. 生成的 C# 返回类型允许 null，不能用 null-forgiving operator 掩盖资源未加载。
6. 分阶段实施
Phase 0：盘点和保护网
- 列出所有 Object 派生类、PPtr<T> 使用点、Asset 类型和 C# wrapper。
- 为现有 Texture/Sprite load、scene serialization、C# wrapper identity 补回归测试。
- 增加日志：资源加载来源、path 到 FileID/AssetId 解析、PPtr 未解析原因。
完成条件： 可以复现并测试当前 SpriteRendererComponent.sprite 的 C# 赋值、保存、重载场景和重新读取。
Phase 1：稳定资产身份
- 在 importer 生成/维护稳定 AssetId，不再让路径哈希充当主身份。
- Asset registry 维护 AssetId <-> 当前路径；支持 rename/move 后查找。
- Serializer 同时支持旧 FileID 格式和新 AssetId 格式。
完成条件： 移动纹理文件后，引用它的场景无需手工修复且可加载。
Phase 2：AssetManager 产出运行时 Object
- 先落地 TextureAsset → Texture2D 和 SpriteAsset → Sprite。
- 将 TextureManager / SpriteLoader 的对外入口改为接收资产解析结果；旧 path API 标记 deprecated，仅为兼容层服务。
- 修复 TextureAsset::m_gpu_texture 未赋值的问题。
完成条件： C++、C#、场景加载三条路径加载同一资源时拿到同一个 native InstanceID。
Phase 3：ObjectHandle 缓存与失效契约
- ObjectHandle 的共享控制块和 Object 销毁失效已实现；补齐 handle 拷贝、销毁、fallback、generation 不匹配测试。
- 明确对象销毁/资源卸载只能发生在不与 system 读取竞争的安全点；若需要并发卸载，再设计 pin/read-lease，不能只依赖 atomic 裸指针。
- 后续单独迁移 C# wrapper cache、销毁通知和 shutdown 顺序，不将其误认为已由 native handle 缓存解决。
完成条件：复制 handle 后对象销毁，所有副本均返回空；缓存命中不查 registry；C# wrapper 失效行为有独立测试。
Phase 4：系统运行时引用绑定
- 保留 PPtr<T> 的 ObjectID 序列化形式；新增场景/Prefab 反序列化后的 RuntimeReferenceResolver，生成非序列化 ObjectHandle 绑定。
- 先以 SpriteRenderer 或 AudioSource 做试点；改造 system 消费 handle，移除该试点 update 路径中的 loadObject 和 PPtr 缓存回写。
- 运行时脚本/编辑器改引用、组件新增、异步场景提交和资源重载都在 system 执行前刷新绑定；脚本 setter 负责通知失效。
- 依次迁移 Mesh/Animator/Tilemap 等及嵌套依赖；Animator 当前帧 Sprite 使用 transient override，不覆盖持久 PPtr。
完成条件：系统 update 不访问 PPtr、不调用同步资源加载；反序列化、动态修改、卸载/重载场景均能在运行前得到有效 handle 或明确的未解析状态。
Phase 5：扩展与清理
- 接入 TextureCubemap，再按需求接入 Material、Mesh、Shader、AnimationClip、AudioClip。
- 删除废弃的直接路径加载 API 和冗余缓存。
- 完成性能测试和资产热重载策略。
完成条件： 新增一个 Object 资产类型只需要声明 runtime 类、Asset loader 和 C# factory/生成元数据；不需要修改 Resources 的类型分支或组件桥接核心。
7. 重点改动文件
目的
主要文件
ObjectHandle 控制块、generation 与失效
runtime/core/object/object_id.h、object.h/.cpp
持久引用与运行时绑定
runtime/core/object/pptr.h、RuntimeReferenceResolver、组件 runtime binding
旧/新引用序列化兼容
runtime/core/meta/serializer/serializer.h
资产注册和 runtime object load
runtime/resource/asset/*、runtime/resource/resource_manager.*
Texture/Sprite 运行时实例
runtime/function/render/texture/texture.*、runtime/service/sprite/sprite_loader.cpp
C# Object cache、factory、Resources API
scriptcore/Source/Object.cs、Resource/Resources.cs、Render/*
C#/C++ glue
runtime/function/script/script_glue.cpp、metaparser/parser/generator/script_binding_generator.cpp
组件引用恢复
runtime/function/world/systems/sprite_renderer_system.cpp
8. 验收测试
必须至少覆盖以下场景：
1. Resources.Load<Texture>(path)、Resources.Load<Sprite>(path) 和 C++ AssetManager 对同一资产返回同一 runtime Object。
2. C# 多次按 InstanceID 查找同一活对象，得到同一 wrapper；销毁后 wrapper 失效且 cache 条目删除。
3. C# 给 SpriteRendererComponent.sprite 赋值，C++ 获得类型正确的 PPtr<Sprite>；错误对象类型被拒绝。
4. 场景保存后，PPtr 使用 AssetId；读取旧路径格式的场景仍可运行并在下次保存时迁移。
5. ObjectHandle 缓存命中直接返回对象；对象销毁后原 handle 及所有副本均返回 null；identity fallback 校验 id + generation。
6. 场景/Prefab 解析后，runtime binding 在 system start 前建立；运行时引用变化在下一次 system 执行前刷新。
7. system update 不执行 loadObject，不通过 PPtr 获取/回写解析缓存；资源加载失败产生明确的绑定状态/诊断。
8. 移动/改名资产文件后，已保存场景仍能通过持久 ObjectID 解析引用。
9. Texture、Sprite、TextureCubemap 的 native 类型到 C# wrapper 映射完整；未知类型返回可诊断错误而不是静默裸 Object。
10. 引擎 shutdown、资源卸载和脚本 reload 不发生悬空 native 指针访问；并发卸载要么被安全点阻止，要么由 lease 保护。
9. 风险与兼容策略
- 序列化兼容： 先双读、后单写；保留旧 FileID/path 解析至少一个发布周期。
- 性能：资源加载只发生在 resolver/准备边界；run_system 使用已绑定 ObjectHandle，缓存命中不查 registry。
- 脚本兼容： 保留 InstanceID 只读属性和现有 Texture.Load / Sprite.Load 作为过渡 API；将其实现改为 AssetManager 路径。
- 渐进迁移： 首批仅 Texture/Sprite，确认所有权、生命周期和序列化稳定后再扩展其他资源类型。
- 回退： 每阶段独立提交；新序列化读取失败时可切回 legacy resolver，不能在运行时悄悄创建以路径哈希为身份的替代资产。
10. 推荐的第一批提交顺序
1. 补测试和加载/引用日志。
2. 引入稳定 AssetId 与旧序列化兼容读取。
3. 让 TextureAsset、SpriteAsset 生成并缓存对应 runtime Object。
4. 将 C# Resources.Load 切至 AssetManager。
5. 为已实现的 ObjectHandle 控制块补失效/拷贝测试；C# cache 失效与 native destroy 通知单独排期。
6. 建立 RuntimeReferenceResolver，先迁一个 system，让 run_system 消费 ObjectHandle 且不再加载/回写 PPtr。
7. 迁移脚本 setter 与剩余系统/嵌套依赖，再接入 TextureCubemap 和下一批 Object 资产。
完成后，Object 体系的职责会非常明确：它不是 ECS 或所有 C# 类型的基类，而是 C++/C# 共享运行时资源的安全句柄层；AssetManager 则成为所有可持久化资产身份、导入与加载的唯一入口。