# Object 体系：现状评估与演进建议

本文基于当前代码说明 `Object` 是否值得保留，以及如何改造。结论不是“Object 没用”或“所有类型都应继承 Object”，而是：**Dodoe 已经需要一套 native 运行时资源对象身份，并且 C# 资源 API 已经依赖统一代理基类；应保留 `Object` 概念，修正其注册、句柄、类型与生命周期契约。**

相关文档：[资源资产系统](resource.md)、[对象身份与引用类型](object-reference.md)、[C# 对象代理桥接](../scripting/object-proxy.md)。

## 现状：有需求，但抽象边界有限

### 它实际服务哪些功能

C++ `dodoe::Object` 目前为部分运行时资源对象提供 `ObjectID`、`InstanceID`、generation、名称和全局查找能力。native 资源类如 Mesh、Texture、Material、Sprite、AudioClip 等继承它；`PPtr<T>`、`ResourceManager::findLoaded<T>`、脚本 glue 和 Inspector 会通过对象注册表找回这些对象。

C# `GreenCake.Object` 是上述 native 对象的托管代理基类，提供 `InstanceID + Generation`、代理缓存、managed 类型到 native 类型的注册和有效性检查。`Resources.Load<T>` 返回这些代理。因而移除 `Object` 并不会消除需求，只会迫使这些能力迁移到其他地方。

### 它不负责哪些事情

- 它不拥有 native 对象内存；实际 owner 分布在 ResourceManager、TextureManager、各类型缓存或 Asset 内。
- 它不是资产导入数据库；C++ `Asset` 不继承 `Object`，`AssetHandle<T>` 查的是 Asset。
- 它不是 ECS 基类；native `Entity` 使用 Scene/EnTT 句柄，Component 由 Registry 管理。
- C# `Object` 不是 native 对象镜像，也不是 ECS Entity wrapper；它是带 native 身份的托管代理。

因此建议把它定位为：**可被引擎跨模块和跨 C#/native 识别的运行时资源对象基类**，不要求所有 C++ 对象继承它。

## 当前实现中值得优先解决的问题

### 1. `ObjectID` 索引键可能合并不同身份

`Object::makeKey` 将 UUID 与 `local_id` 左移后 XOR，直接生成 64 位整数用作 `ObjectID → InstanceID` 表的 key。不同的二元组可能生成完全相同的 key；此时容器没有完整 `ObjectID` equality 可用于区分。

**建议：**使用完整 `ObjectID` 作为 map key，实现可靠的 `hash<ObjectID>` 和 `operator==`。哈希冲突应由容器的 equality 判断解决，而不是提前压成唯一整数。

### 2. 重复注册语义不安全

`AllocateInstanceID` 遇到已登记的 key 时，会给新对象复制已有 `InstanceID/generation` 后返回，但不把新对象放进 `InstanceID → Object*` 表，也不标记为 registered。于是新对象和旧对象可能共享编号，但表仍指向旧对象；旧对象先销毁时，新对象不会自动成为新 owner。

**建议：**将唯一性规则变成明确 API：

- 若一个 `ObjectID` 只能有一个规范运行时对象，重复 `register` 应返回现有对象/句柄，或报告创建冲突；不要构造第二个带相同身份的独立对象。
- 若需要多个运行时实例，则持久 `ObjectID` 不应作为运行时实例唯一键；需要区分 asset identity 与 instance identity。

### 3. `ObjectHandle`、generation 与 `PPtr` 没连成完整链路

`ObjectHandle` 已定义 `{InstanceID, generation}`，C# `Object` 使用这两个字段检查有效性；但 native `PPtr<T>` 只保存 `InstanceID`，查询没有 generation 校验。当前 `InstanceID` 单调递增且并不复用，降低了现有运行时的复用风险，但并未形成可复用的安全句柄契约。

**建议：**对外使用统一的 `RuntimeHandle{slot, generation}`；查找时校验 generation。`PPtr<T>` 持有稳定 `ObjectID`，可缓存可失效的 runtime handle；handle 失效后由 resolver 根据持久 ID 再查找或按策略加载。

### 4. 引用解析、加载和类型检查分散

`PPtr::get()` 只查找，不加载；`ResourceManager::loadObject<T>` 才会尝试加载。Mesh、Audio 等系统各自处理 PPtr 未解析后的加载；不同调用点的回退行为不完全相同。`PPtr<T>::get()` 对注册表结果直接 `static_cast<T*>`，自身不验证实际类型。

**建议：**区分并命名明确操作：

- `tryGetLoaded()`：只解析已加载对象；
- `load()` / `resolve()`：交由统一 ResourceResolver/ResourceManager 处理查找、类型校验、必要加载、legacy path 回退和引用回填。

序列化仍保存 `ObjectID` 与必要的兼容路径，不保存运行时 handle。

### 5. C# 与 native 类型表重复维护

C# `Object.RegisterType<T>` 管理 wrapper factory；native `ResourceManager` 有模板类型分派；`script_glue.cpp::native_load_object` 又有一套手写类型名分支。三处支持范围可能不一致，新增一种 C# 资源 wrapper 时需要人工同步多份表。

**建议：**由一个 native 类型描述/注册表提供稳定类型名、native loader 与类型校验信息，并以此生成或验证 C# wrapper 注册表。C# 可以继续有 `Object` 基类和工厂，但注册数据应有自动一致性检查。

### 6. 生命周期所有权与注册表的边界需要固定

注册表保存裸指针，不应成为对象所有者。当前对象所有权由多个 manager、资产或静态缓存持有；应统一规定 owner 销毁对象前如何注销注册表条目，并覆盖加载失败、卸载、重导入、shutdown 等路径。

如果对象注册/销毁可能由多个线程触发，需要明确主线程契约或为注册表与其 owner 的并发操作加同步。不能只保护静态 map，而忽略对象销毁和查找之间的生命周期竞争。

## 建议目标模型

```text
ObjectID（持久资产身份，可序列化）
        │ ResourceResolver / ResourceManager
        ▼
RuntimeObjectRegistry（只查找，不拥有对象）
        │ RuntimeHandle{slot, generation}
        ▼
C++ Object 派生的运行时资源对象（由资源管理器/缓存拥有）
        │ InstanceID + Generation / type name
        ▼
C# GreenCake.Object 派生托管代理
```

职责划分：

| 层 | 职责 | 不负责 |
|---|---|---|
| `ObjectID` | 资产和子对象持久身份 | 表示对象已加载 |
| `RuntimeHandle` | 当前进程内可校验的实例身份 | 跨进程保存 |
| `RuntimeObjectRegistry` | 注册、反查、去重/唯一性校验、类型安全查询 | 拥有对象内存、导入资产 |
| C++ `Object` | 可注册运行时对象的公共接口/类型多态 | ECS Entity/Component 身份 |
| `ResourceManager` / 类型 manager | 加载、缓存、创建和拥有对象 | 充当序列化身份 |
| C# `Object` | native runtime object 的托管代理与缓存 | 拥有 native 对象或代表 ECS Entity |
| `PPtr<T>` / `AssetRef<T>` | 持久引用及可选运行时缓存 | 隐式混合“查询”与“加载” |

不要求立即创建多层抽象或大规模改名；关键是让职责和不变量先明确。

## 推荐迁移顺序

### 阶段一：先修安全与契约，不改序列化

1. 将注册表的持久 key 改为完整 `ObjectID`。
2. 明确重复 `ObjectID` 的行为，并确保 factory/loader 先查重再构造。
3. 统一哪些对象允许未注册默认构造、哪些构造必须注册；最好把注册变为显式操作或显式 tag/factory，避免仅凭构造函数重载决定身份。
4. 为 `PPtr` 增加类型校验与失效句柄测试。
5. 明确注册表的线程访问契约。

### 阶段二：引入强 runtime handle 和统一 resolver

1. 在保持 `InstanceID` ABI 兼容的前提下，让 native 内部统一使用带 generation 的 handle。
2. C# native call 可以返回一次性完整 handle/代理信息，避免先返回 ID 再分别查询 generation 与类型名。
3. 引入统一 `tryGetLoaded` 和 `load/resolve` API；将 Mesh、音频等系统中的重复补救逻辑逐步迁入。
4. 序列化格式保持 `{asset_id, sub_object_id, legacy_path?}`，不写 runtime handle。

### 阶段三：统一跨语言类型注册

将 native 类型名、loader、可脚本化标记和 C# wrapper factory 汇入一个可验证的注册流程。为每种公开类型做启动/构建时检查：native 有 loader、C# 有 factory、名字一致、空引用表示明确。

### 阶段四：固化 owner 与卸载协议

为每类运行时对象记录唯一 owner，定义创建、注册、卸载、注销和 shutdown 的顺序。注册表仅做弱索引；资源管理器负责对象所有权和依赖卸载。清除顺序必须保证不存在仍可查询到的悬空裸指针。

## 建议的最低测试集

- 两个不同 `ObjectID` 即使哈希值相同，也不会被视为相同身份。
- 同一 `ObjectID` 并发/重复加载只得到一个规范对象，或按既定多实例规则得到多个不同 runtime handle。
- 对象销毁后，旧 `RuntimeHandle` 因 generation 不匹配而解析失败。
- 持久 `PPtr` 在场景反序列化后能按策略解析/加载；序列化不包含 `InstanceID`。
- 错类型 `ObjectID` 不能通过 `PPtr<T>` 静态转换伪装成目标类型。
- C# wrapper 注册和 native loader 类型集合保持一致，空引用返回可空结果。
- unload、reimport、shutdown 后 native registry 与 C# 代理缓存表现符合生命周期契约。

## 结论

**保留 C++ `Object` 与 C# `GreenCake.Object` 是合理的，因为当前资源运行时和脚本 API 已经需要统一对象身份与代理。**但不应以“UE/Unity 有 Object”为理由照搬；应按 Dodoe 已有职责把它定义为 runtime resource object 的共同抽象。

当下优先级不是让 `Entity` 或 Component 继承 `Object`，也不是直接移除 `Object`，而是修复完整 `ObjectID` 索引、重复注册、generation handle、PPtr 类型安全、统一 resolver、跨语言类型注册和 owner 生命周期。