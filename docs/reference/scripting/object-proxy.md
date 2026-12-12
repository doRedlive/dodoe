# C# 对象代理与 native Object

本文说明 C# `GreenCake.Object` 和 C++ `dodoe::Object` 如何配合。二者不是同一对象在两种语言中的内存映射：C++ 对象由 native 代码创建和拥有；C# 对象是保存 native 身份信息的托管代理。

相关文档：[资源资产系统](../core/resource.md)、[对象身份与引用类型](../core/object-reference.md)、[Object 设计评估与演进建议](../core/object-system-design.md)。

## 两侧分别是什么

### C++ `dodoe::Object`

C++ `Object` 是一部分运行时资源对象的 native 基类。它有 `ObjectID`、`InstanceID`、generation、name，并参与 native 对象注册表。`Mesh`、`Material`、`Texture` 层级、`Sprite`、`AudioClip`、`Prefab` 等运行时对象继承它；`Asset`、ECS `Entity` 和 Component 不因此继承它。

### C# `GreenCake.Object`

C# `Object` 保存 `InstanceID` 和 `Generation`，以及 C# 侧的代理缓存和类型工厂表。它不保存 native 指针、不拥有 native 对象。比如 C# `Mesh` 的实例是通过 native 类型名注册的代理工厂创建的。

```text
native Object* ← native 对象拥有者负责生命周期
      ↕ InstanceID + Generation + native type name
C# GreenCake.Object 派生代理 ← managed 静态缓存负责复用代理
```

C# wrapper 与 native 对象通过 ABI/native calls 间接通信，不共享 C++ 对象内存。

实现：

- Native：`engine/src/runtime/core/object/object.h`、`object.cpp`
- Managed：`engine/src/scriptcore/Source/Object.cs`
- Native bridge：`engine/src/runtime/function/script/script_glue.cpp` 中 `native_object_get_type_name`、`native_object_is_alive`、`native_object_get_generation`

## C# 代理的创建与有效性

C# `Object.RegisterType<T>(nativeTypeName, factory)` 同时记录 managed 类型到 native 类型名的对应关系，以及 native 类型名到代理工厂的映射。wrapper 类型通常在静态构造函数中注册。

`GetOrCreate(instanceID)` 的主要过程：

```text
Object.FindObjectFromInstanceID<T>(instanceID)
  → EnsureRegistered<T>() 执行 T 静态构造，确保类型 factory 注册
  → GetOrCreate(instanceID)
      → 查 C# instance cache，缓存代理仍有效则返回
      → Native_ObjectGeneration(instanceID)
      → Native_ObjectGetTypeName(instanceID)
      → 按 native type name 找 factory
      → 创建并缓存 managed wrapper
```

`IsValid` 通过 `Native_ObjectIsAlive(instanceID, generation)` 确认 native 对象是否仍存在。当前有效性结果按 `s_validationEpoch` 缓存；`SystemDispatcher` 在脚本生命周期回调开始时推进 epoch，避免同一个 epoch 内对同一代理重复跨边界查询。

实现：`engine/src/scriptcore/Source/Object.cs`、`SystemDispatcher.cs`、`engine/src/runtime/function/script/script_glue.cpp`。

## `Resources.Load<T>` 全链路

C# `Resources.Load<T>(path)` 加载的是运行时对象代理，不是 `AssetHandle<T>`：

```text
C# Resources.Load<Mesh>(path)
  → Object.EnsureRegistered<Mesh>() / GetNativeTypeName(typeof(Mesh))
  → FilePath.Resolve(path)，检查文件存在
  → NativeCalls.Native_LoadObject(fullPath, typeName)
  → native_load_object(path, type_name)
  → ResourceManager::loadObjectByPath<Mesh>(FileID(path))
  → AssetManager::resolvePathToRef(path)
  → ResourceManager::loadObject<Mesh>(ObjectID)
  → findLoaded<Mesh> 或类型 loader
  → 返回 native Mesh::InstanceID
  → Object.FindObjectFromInstanceID<Mesh>(instanceID)
  → 创建或复用 C# Mesh 代理
```

C# 入口：`engine/src/scriptcore/Source/Resource/Resources.cs`。

native bridge：`engine/src/runtime/function/script/script_glue.cpp` 的 `native_load_object`。`ResourceManager` 的模板类型分派在 `engine/src/runtime/resource/resource_manager.h`，路径解析入口为 `loadObjectByPath`。

注意：`native_load_object` 当前是按类型名手写分支，不是由 C# 注册表自动生成的通用路由。当前代码的分支集合与 native `ResourceManager::loadObject<T>` 支持类型，以及 C# wrapper 注册类型并不完全一致。例如 C# 有 `TextureCubemap`、`Prefab` wrapper，但此路径没有对应分支；反过来 native `ResourceManager` 支持 `Skeleton`、`AnimClip`、`Tileset`、`UIDocument` 等类型，而当前 C# wrapper 注册集合没有它们；`AnimationClip` 分支当前加载的是 `Anim2DClip`。增加一种可脚本加载资源，必须核对三个环节：C# wrapper factory、native 类型名与加载分派、`ResourceManager` 对应 loader。

## ECS NativeComponent 属性如何返回资源代理

C# NativeComponent 代理与 C# `Object` 代理是两回事。前者按 ECS Entity 获取组件，后者代表资源类 native Object。

以 SpriteRenderer 的 Sprite 属性为例：

```text
C# SpriteRendererComponent.Sprite getter
  → NativeCalls.SpriteRendererComponent_Sprite_Get(Entity.ID)
  → native glue 用 Entity UUID 找 Scene/EnTT 组件
  → 读取组件中的 PPtr<Sprite>::get()
  → native 返回 Sprite 的 InstanceID（无对象时为 0）
  → C# Object.FindObjectFromInstanceID<Sprite>(id)
  → 返回 C# Sprite wrapper 或 null
```

setter 方向：

```text
C# Sprite wrapper
  → 传 value.InstanceID（空值传 0）
  → native glue 按 InstanceID 查 Object*
  → 将其写入组件 PPtr<Sprite>
```

生成代码位于 `engine/src/_generated/script/NativeComponents.generated.cs` 和 `script_glue.generated.cpp`；生成规则位于 `engine/src/metaparser/parser/generator/script_binding_generator.cpp`。

NativeComponent 中用于查 ECS 的 `Entity.ID` 是 Entity UUID；资源 wrapper 的 `InstanceID` 是运行时资源对象 ID。这两个整数类型/身份域不同，不要混为一谈。

## 这里的 Object 不包含什么

- C# `Object` 不代表 C# 所有 class，也不代表 native ECS Entity/Component。
- C++ `Object` 不包含 AssetManager 的导入状态或资产元数据管理；`Asset` 是独立层。
- C# wrapper 不负责释放 native 对象；native 资源管理器/缓存/Asset 等拥有实际对象。
- `Resources.Load<T>` 不是 importer API；路径必须能解析为已有资产身份并由 runtime loader 支持。
- NativeComponent 属性 getter 是引用解析路径，不保证发生懒加载。系统使用点可能另行调用 `ResourceManager::loadObject`。

## 当前桥接的设计风险

1. **分派重复维护**：C# `RegisterType`、native type name、`native_load_object` 硬编码分支、ResourceManager loader 列表互相独立，容易不一致。
2. **代理构造需要多次 native 查询**：native load 返回 ID 后，C# 分别查询 generation 和 type name；可以考虑统一返回强类型句柄信息，或通过一次注册表查询获得。
3. **可空性不统一**：某些生成属性把可能为空的查找结果用 `!` 表示成非空类型；空的 native 引用可能最终是 null，API 应表达这种可能性。
4. **C# 有效性是 epoch 缓存**：代理在一个 epoch 中读取到的 `IsValid` 结果可能暂时滞后于 epoch 内发生的 native 销毁。跨边界有效性语义需要明确定义。
5. **类型注册受初始化顺序影响**：按 native type name 创建代理需要对应 managed factory 已注册；确保静态构造已执行，否则可能找不到 wrapper factory。
6. **native 引用 setter 的类型安全**：只传 `InstanceID` 时，native glue 必须校验对象真实类型；单靠 C# 泛型属性类型不足以约束 native 对象。

建议的演进方向不是删掉 C# `Object`，而是让它作为稳定的 managed resource proxy 基类；native 侧以显式注册表/带 generation 的 RuntimeHandle 管理对象身份，并建立统一类型注册信息。详细方案见[Object 设计评估与演进建议](../core/object-system-design.md)。
