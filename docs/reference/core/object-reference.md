# 对象身份与引用类型

本文梳理资源相关身份类型及它们之间的转换。它们名字相近，但表示不同事物：`FileID` 标识路径，`ObjectID` 标识资产或子对象，`InstanceID` 标识当前进程中的 native 对象实例，`PPtr<T>` 则是组件等数据中使用的非拥有型引用。

相关文档：[资源资产系统](resource.md)、[C# 对象代理桥接](../scripting/object-proxy.md)、[Object 设计评估与演进建议](object-system-design.md)。

## 身份类型速览

| 类型 | 表示 | 可否序列化为持久引用 | 能否直接取得对象 | 典型用途 |
|---|---|---:|---:|---|
| `FileID` | intern 后的路径 ID | 不应作为资产身份持久化 | 否 | 在路径与 AssetManager API 之间传路径 |
| `ObjectID` | `{ asset_id, local_id }` | 是 | 否 | 资产主对象/子对象身份，序列化引用 |
| `InstanceID` | 当前进程中的对象编号 | 否 | 通过 Object 注册表查询 | native 查找、C# 代理关联 |
| `ObjectHandle` | `{ InstanceID, generation }` | 否 | 设计上用于校验运行时实例代际 | 防止 stale runtime handle |
| `PPtr<T>` | `ObjectID` + 可选 `InstanceID` + legacy path | 序列化时只写持久字段 | `get()` 只查已注册对象 | 组件、资源对象之间的弱引用 |
| `AssetHandle<T>` | `ObjectID` | 是/可复制 | 查找 Asset，不自动加载 | 资产层的类型化访问 |

实现主要位于 `engine/src/runtime/core/object/`、`engine/src/runtime/resource/file/` 和 `engine/src/runtime/resource/asset/`。

## `FileID`：路径标识

`FileID` 内部保存 intern ID，可由路径构造，并能取回规范化/缓存的路径。它不是 UUID，也不证明路径对应的文件已经导入。通常流程是 `FileID(path)` 交给 `AssetManager`，再解析为 `ObjectID`。

实现：`engine/src/runtime/resource/file/file_id.h`、`file_id.cpp`。

## `ObjectID`：持久资产身份

`ObjectID` 由 `UUID asset_id` 与 `UInt32 local_id` 组成。相同资产中的多个子对象可以共用 `asset_id`，用不同 `local_id` 区分；`local_id == 0` 常表示该资产的主对象。

```text
ObjectID{asset_id, local_id}
```

`isValid()` 只检查 UUID 是否有效：它**不代表资产已在数据库注册、已加载，或 local_id 对应的子对象确实存在**。

解析路径的主链：

```text
FileID(path)
  → AssetManager::resolvePathToRef(file_id)
      → 规范化绝对/相对路径
      → 查 m_path_to_asset_id
      → 未命中时读取旁置 .meta 的 GUID
      → 返回 ObjectID{guid, 0} 或空 ID
```

子资源解析：

```text
AssetManager::resolveSubObjectRef(file_id, local_id)
  → resolvePathToRef(file_id)
  → 读取 .meta 的 sprites[]
  → 查 SpriteMeta.local_id
  → 返回 ObjectID{asset_id, sprite_local_id}
```

当前 `resolveSubObjectRef` 是针对 `.meta` 中 Sprite 子资源元数据的路径，不是一个对任意资源类型通用的子对象目录。

实现：`engine/src/runtime/core/object/object_id.h`、`engine/src/runtime/resource/asset/asset_manager.cpp`、`engine/src/runtime/resource/asset/importer/import_settings_io.cpp`。

## `InstanceID` 与 `ObjectHandle`：运行时身份

`InstanceID` 是 `Int32`，只用于当前进程。C++ `Object` 通过静态表提供两类映射：

```text
InstanceID → Object*
ObjectID   → InstanceID
```

有 `ObjectID` 的对象经注册后，可由 `FindInstanceID(ObjectID)` 找到实例编号，再经 `FindObjectFromInstanceID(InstanceID)` 取对象。对象销毁时会从注册表移除。

`ObjectHandle` 定义为 `{ id, generation }`，并提供相等比较。但当前 `PPtr<T>` 保存的是 `InstanceID`，不是完整 `ObjectHandle`；`PPtr::get()` 也没有调用 `Object::isAlive(id, generation)`。因此不能假设所有 C++ 引用都已经享受到 generation 校验。

C# `GreenCake.Object` 则保存 `InstanceID + Generation`，其 `IsValid` 通过 native `Object::isAlive` 检查。此处的 generation 用于 C# 代理有效性校验，和 native `PPtr` 当前的裸 `InstanceID` 快速路径需分别看待。

实现：`engine/src/runtime/core/base.h`（`InstanceID`）、`object_id.h`（`ObjectHandle`）、`object.h`、`object.cpp`、`engine/src/scriptcore/Source/Object.cs`。

## `PPtr<T>`：非拥有型引用

`PPtr<T>` 保存：

- `ObjectID`：持久身份；
- `InstanceID`：可选的运行时对象缓存；
- `legacy_path`：旧数据兼容或回退路径。

`get()` 的行为是：

```text
若 m_instance_id != 0：
  Object::FindObjectFromInstanceID(m_instance_id)
否则若 ObjectID 有效：
  Object::FindInstanceID(ObjectID)
  → Object::FindObjectFromInstanceID(InstanceID)
否则：
  nullptr
```

注意它不拥有对象、不触发加载，也不导入文件。`isValid()` 表示引用字段中有 ID，不表示目标对象存活；`operator*` 直接解引用 `get()` 的结果，调用方必须保证非空。

若 PPtr 中缓存了非零 `InstanceID`，但该 ID 已无法查到对象，`get()` 会直接返回空，不会在同一次调用中退回 `ObjectID` 查找。某些系统在发现空对象后会显式调用 `ResourceManager::loadObject`，但这不是 PPtr 自身保证的行为。

实现：`engine/src/runtime/core/object/pptr.h`。

## `AssetHandle<T>`：资产层句柄

`AssetHandle<T>` 也保存 `ObjectID`，但它引用的是 `Asset` 派生类型，而不是 C++ `Object` 派生的运行时对象。其 `get()` 从 `AssetManager` 查找资产实例；`isLoaded()` 检查资产加载状态；两者都不会因为调用本身自动加载。

```text
AssetHandle<MeshAsset> → AssetManager::findAsset<MeshAsset>(asset_id)
PPtr<Mesh>             → Object registry 查找运行时 Mesh
```

这是同一个资源生命周期中不同层次的引用，不能互换。

实现：`engine/src/runtime/resource/asset/asset_handle.h`、`engine/src/runtime/resource/resource_manager.h` 中 `AssetHandle<T>::get()`。

## 序列化规则

`Serializer` 对 `PPtr<T>` 写出 `asset_id`、`sub_object_id`，以及可选的相对 `legacy_path`；**不写 `InstanceID`**。反序列化会重建以 `ObjectID` 为主的 PPtr，并兼容旧的 `file_id`/`uuid` 形式。这个阶段只恢复身份，不解析或加载 native 运行时对象。

`AssetHandle<T>` 的序列化形式也使用资产 UUID 和子对象 ID。

实现：`engine/src/runtime/core/meta/serializer/serializer.h`（`write`/`read` 的 `is_pptr`、`is_asset_handle` 分支）。

## 典型调用栈：从持久引用到运行时对象

以 MeshRenderer 中的 `PPtr<Mesh>` 为例：

```text
场景反序列化
  → Serializer::read(PPtr<Mesh>)
  → 得到 ObjectID，InstanceID 尚未绑定
  → MeshRendererRunSystem::syncRenderObject
  → PPtr<Mesh>::get() 查当前已注册对象
  → 未命中时 ResourceManager::loadObject<Mesh>(asset_id, local_id)
  → findLoaded<Mesh>(ObjectID)
  → loadMesh → loadAssetSync<MeshAsset> → Mesh::Create
  → Mesh 构造/注册运行时身份
  → PPtr<Mesh> 回填运行时对象
```

MeshRenderer 用例见 `engine/src/runtime/function/world/systems/mesh_renderer_run_sys.cpp`。音频系统也会在 `PPtr<AudioClip>` 尚未解析时显式加载并回写，可见 `audio_play_run_sys.cpp`。

## 当前实现的约束

1. `Object::makeKey` 把 `ObjectID` 先压成 `UInt64` XOR 值，再作为注册表 key；它可能把不同的 `(asset_id, local_id)` 映射到相同整数。应使用完整 `ObjectID` 作为 map key，并通过 hash 与 equality 区分对象。
2. 同一 `ObjectID` 再次注册时，当前实现复用旧 `InstanceID`，但新对象不会替换注册表中的对象指针；创建方必须先去重，否则生命周期可能不一致。
3. `PPtr<T>::get()` 使用 `static_cast<T*>`，自身不校验动态类型，也不验证 generation。
4. 资产引用解析与资源加载分散：不同运行时系统各自决定何时由 PPtr 转为已加载对象。
5. `ObjectHandle` 已定义，但并未作为 PPtr 和主要 native 查找 API 的统一句柄。

这些是现状和演进议题，不代表 `ObjectID`、`PPtr` 的概念没有价值。总体设计建议见[Object 设计评估与演进建议](object-system-design.md)。
