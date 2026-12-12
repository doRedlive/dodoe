# 资源资产系统

本文描述 Dodoe 的资产从源文件进入项目，到运行时被系统使用的主要路径。相关专题：

- [对象身份与引用类型](object-reference.md)：`Asset`、`ObjectID`、`InstanceID`、`PPtr<T>`、`FileID` 的边界。
- [C# 对象代理桥接](../scripting/object-proxy.md)：`GreenCake.Object`、`Resources.Load<T>` 和 NativeComponent 资源属性。
- [Object 设计评估与演进建议](object-system-design.md)：当前实现的缺口与建议的重构顺序。

## 模块速览

代码位于 `engine/src/runtime/resource/`：

| 子模块 | 关键类型/职责 |
|---|---|
| `resource_manager.*` | `ResourceManager`：运行时对象的按需加载与类型分派 |
| `asset/*` | `Asset`、`AssetManager`、运行时 `AssetDatabase`、`AssetHandle`、importer、具体 Asset 类型 |
| `file/*` | `FileID`、`FileSystem`、路径规范化与文件定位 |
| `parser/*` | 纹理、网格等资源数据的解析和缓存 |
| `res_type/*` | 场景序列化载荷，如 `SceneRes`、`EntityRes`、`ComponentRes` |

注意两个同名数据库不是一回事：运行时 `dodoe::AssetDatabase` 保存资产元数据索引；编辑器 `cakery::AssetDatabase` 异步刷新并构造资产浏览器数据。

## 对象分层

一次资产使用通常跨越三个层次：

1. **源文件及导入信息**：源文件、旁置 `.meta`、模型缓存或生成的材质文件。
2. **资产索引对象**：`AssetManager` 按 UUID 保存 `AssetMetaData` 并构造 `Asset` 实例。`Asset` 描述类型、路径、依赖和加载状态。
3. **运行时对象**：例如 `Mesh`、`Texture2D`、`Sprite`，供渲染、世界、音频等系统使用；部分类型继承 C++ `Object`，可被 `PPtr<T>` 和脚本代理查询。

`Asset` 不继承 `Object`。`AssetHandle<T>` 指向资产层的 `Asset`；`PPtr<T>` 指向运行时 `Object` 派生对象。二者可以使用相同的 `ObjectID` 表达对应资源身份，但不能混为同一个实例或生命周期。详见[对象身份与引用类型](object-reference.md)。

## 导入入口与主函数栈

### 编辑器单文件导入

```text
AssetController::importAsset(path)
  → EditorSession::execute(AssetImportCommand)
  → RuntimeBackend::execute / handleCommand(AssetImportCommand)
  → AssetManager::ensureImported(absolute_path)
  → EnsureBuiltinImporters()
  → AssetManager::importSourceFile(...)
  → ImporterRegistry::find(extension)
  → ImportSettingsIO::LoadOrCreate(...)
  → importer->import(ImportContext)
  → 写回 AssetMetaData / AssetDatabase
  → ensureAssetInstance(...)
  → resolvePathToRef(FileID(path))
```

`ensureImported` 会校验文件存在且位于项目 Assets 目录内，再按扩展名选择导入路径。Prefab 有单独分支；Tileset 另有 `ensureTilesetImported`。单文件导入成功后返回对应 `ObjectID`，而不是直接返回一个已创建的任意运行时对象。

关键实现：

- `engine/src/editor/core/application/AssetController.cpp`：`AssetController::importAsset`
- `engine/src/editor/core/EditorSession.cpp`：`EditorSession::execute`
- `engine/src/editor/backend/RuntimeBackend.cpp`：导入命令处理
- `engine/src/runtime/resource/asset/asset_manager.cpp`：`ensureImported`、`importSourceFile`

### `.meta` 与增量导入

`ImportSettingsIO` 读写源文件旁的 `.meta`。其中 `guid` 是资产身份，`importer` 指明导入器，`settings` 保存导入选项；某些类型还存子资源数据，例如 Sprite 的 `local_id`、pivot 和 slice。

`LoadOrCreate` 的行为是：读取现有 `.meta`；若缺失或没有有效 GUID，则生成 GUID；若设置或 importer 缺省，则补默认值并保存。`importSourceFile` 会比较源文件时间、`.meta` 时间与导入签名，以决定复用已有元数据/资产实例还是重新导入。成功导入后更新 `source_file_mtime`、`meta_file_mtime`、`import_signature` 和依赖列表。

实现：`engine/src/runtime/resource/asset/importer/import_settings_io.cpp` 中的 `Load`、`Save`、`LoadOrCreate`；`engine/src/runtime/resource/asset/asset_manager.cpp` 中的 `importSourceFile`。

### 内置 importer 与解析代表

`AssetManager::EnsureBuiltinImporters` 注册内置导入器，包括纹理、Sprite、模型、Tiled、音频、Cubemap 和 UI 文档等类型。Importer 由注册表按扩展名或名称选择。

模型导入主链：

```text
ModelImporter::import(ctx)
  → MeshBlob::BuildMeshImport(source, asset_dir, ...)
      → Assimp::Importer::ReadFile(...)
      → 解析节点层级、几何、材质、骨骼和动画
  → SaveMeshCache(... + ".domesh")
  → 导入/记录材质纹理依赖
  → 创建或更新 MaterialAsset，写出材质资产文件
  → 返回 MeshAsset
```

运行时再次读取模型数据时，`MeshBlob::load` 优先读取 `.domesh` 缓存；缓存不可用时再解析源文件。纹理导入由 `TextureImporter` 创建 `TextureAsset` 并读取纹理数据。不同 importer 的产物和解析策略并不相同，不应把所有导入都理解成“生成一种统一二进制文件”。

实现：`engine/src/runtime/resource/asset/importer/model_importer.cpp`、`engine/src/runtime/resource/parser/mesh_blob.cpp`、`engine/src/runtime/resource/asset/importer/texture_importer.cpp`。

## 刷新与持久化索引

运行时 `AssetManager::loadAssets` 根据活动项目确定 Assets 目录，创建运行时 `AssetDatabase`，从项目 `Configs` 载入数据库；随后调用 `refreshAssets()`。

编辑器刷新是异步扫描链：

```text
AssetController::refresh
  → AssetRefreshCommand
  → RuntimeBackend 触发 cakery::AssetDatabase::refresh
  → TaskScheduler.async(AssetManager::scanAssets)
  → safe point 检测任务结束
  → cakery::AssetDatabase::finalize
      → AssetManager::applyRefreshResult
      → buildFromDatabase
      → changed.fire()
```

`scanAssets` 扫描项目 Assets，排除 `.meta`，收集已知文本资产和可导入扩展名；`applyRefreshResult` 注册文本资产或调用 importer，并清理已删除路径。编辑器侧数据库把运行时元数据转换为浏览器条目。运行时数据库持久化 UUID、类型、路径、时间戳、导入签名、依赖等信息，通常保存为 `Configs/asset_database.json`。

实现：

- 运行时：`engine/src/runtime/resource/asset/asset_manager.cpp` 中 `loadAssets`、`scanAssets`、`applyRefreshResult`
- 数据库：`engine/src/runtime/resource/asset/asset_database.cpp`
- 编辑器数据库：`engine/src/editor/services/AssetDatabase.cpp`
- backend safe point：`engine/src/editor/backend/RuntimeBackend.cpp`

## 运行时按需加载

`AssetManager::loadAssetSync<T>(uuid)` 的核心步骤：

```text
findAsset<T>(uuid)
  → 已 Loaded：直接返回
  → 正在 Loading：返回空
  → 设置 Loading
  → asset->loadFromSource(absolute_path)
  → 成功标记 Loaded / 失败标记 Failed
```

`loadAssetAsync` 当前是把同步加载提交给 `TaskScheduler` 的异步包装。资产登记和资产内容加载因此是两个阶段：登记后仍可能为 `Unloaded`。

`ResourceManager::loadObject<T>(asset_id, local_id)` 面向运行时对象：先查已创建的对象，再按 `T` 分派到 Mesh、Texture、Sprite、Material 等具体加载函数。以 Mesh 为例：

```text
ResourceManager::loadObject<Mesh>(asset_id, local_id)
  → findLoaded<Mesh>(ObjectID)
  → loadMesh(asset_id, local_id)
  → AssetManager::loadAssetSync<MeshAsset>(asset_id)
  → MeshAsset::loadFromSource(...)
  → Mesh::Create(ObjectID, MeshAsset)
  → 返回 Mesh*
```

`AssetHandle<T>::get()` 只查找已登记的 `Asset`，不触发 `loadAssetSync`。同理，`PPtr<T>::get()` 只尝试解析已有的运行时 `Object`，不负责导入或加载。运行时系统需要时由 `ResourceManager` 加载；目前部分系统会自行处理“PPtr 尚未解析时加载”的逻辑，见[对象系统设计评估](object-system-design.md)。

## 运行时使用示例

### Mesh 渲染

`MeshRendererRunSystem::syncRenderObject` 先尝试从组件的 `PPtr<Mesh>` 取 Mesh；若没有已解析对象但 `ObjectID` 有效，则调用 `ResourceManager::loadObject<Mesh>`；必要时再尝试 legacy path。成功后回填 `PPtr`，构造 render object 并提交 `RenderCommandQueue::AddPrimitive`。

调用链：

```text
MeshRendererRunSystem::syncRenderObject
  → PPtr<Mesh>::get()
  → ResourceManager::loadObject<Mesh>(ObjectID)
  → ResourceManager::loadMesh
  → AssetManager::loadAssetSync<MeshAsset>
  → MeshAsset::loadFromSource
  → Mesh::Create
  → buildRenderObject
  → RenderCommandQueue::AddPrimitive
```

### 场景加载

场景不是模型 importer 的路径。`World::loadScene` 查找 `SceneAsset` 并同步加载；`SceneAsset::loadFromSource` 读 JSON、经 `Serializer` 解析 `SceneRes`，再由 World/Scene 反序列化实体和组件。

### 音频

音频播放系统发现组件内 `PPtr<AudioClip>` 只有持久 `ObjectID`、尚无运行时对象时，会调用 `ResourceManager::loadObject<AudioClip>` 并回写引用。`AudioClip` 来自对应的 `AudioClipAsset`。

## 需要记住的边界

- `ensureImported` 是导入/注册入口；`loadObjectByPath` 是从已有路径身份解析并加载运行时对象，二者不等价。
- `AssetHandle`、`PPtr` 都是引用，不代表它们指向的内容已经加载。
- `Asset` 是索引及加载层对象；`Mesh`、`Texture` 等是运行时对象；不能只因为两者共享 `ObjectID` 就认为是同一实例。
- `FileID` 是路径 intern 标识，不是资产 UUID。
- ECS `Entity` 和 Component 由 Scene/Registry 管理，不继承 `Object`。
- C# 代理和 native `Object` 的关系见[C# 对象代理桥接](../scripting/object-proxy.md)。
