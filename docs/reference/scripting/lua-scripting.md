# Lua 脚本编写参考

## 总览

Lua 脚本通过 `LuaScriptExtension` 内嵌运行，当前提供三类入口：

- **全局主脚本**：项目 `Assets/Scripts/main.lua`，运行时启动时加载。
- **组件脚本**：继承 `dodoe.ScriptBehaviour` 的 Lua 类，由 `LuaScriptComponent` 挂载到实体上。
- **工具脚本**：通过 `LuaScriptExtension::executeFile` 执行的独立脚本。

Lua API 统一挂载在全局 `dodoe` 表下，全局单例/服务通过 `getXxx()` 获取：

| API | 说明 |
|---|---|
| `dodoe.getWorld()` | 全局唯一的 `World` |
| `dodoe.getResourceManager()` | 全局 `ResourceManager` |
| `dodoe.getTimeSystem()` | `TimeSystem` |
| `dodoe.getWindowManager()` / `dodoe.getWindow()` | `WindowManager` / 当前 `Window` |
| `dodoe.getInputManager()` | `InputManager` |

通用模式：服务对象方法使用冒号调用，例如 `world:getActiveScene()`、`input:isActionDown(...)`。

## 生命周期与脚本入口

### main.lua

项目脚本位于 `<Project>/Assets/Scripts/main.lua`。脚本返回一个表，也可以直接在脚本环境中定义全局回调。支持的回调：

```lua
return {
    doStart = function()
    end,

    doUpdate = function(dt)
    end,

    doFixedUpdate = function(fixedDt)
    end,

    doFinalize = function()
    end,
}
```

- `doStart()`：运行时启动时调用一次。
- `doUpdate(dt)`：每帧调用，`dt` 为秒。
- `doFixedUpdate(fixedDt)`：固定步长更新。
- `doFinalize()`：运行时结束或卸载时调用。

回调不需要任何上下文参数，通过 `dodoe.*` 获取全局对象。

### ScriptBehaviour

组件脚本返回一个继承自 `dodoe.ScriptBehaviour` 的类：

```lua
local PlayerController = dodoe.ScriptBehaviour:extend()

function PlayerController:onStart()
    self.speed = 5.0
end

function PlayerController:onUpdate(dt)
    local input = dodoe.getInputManager()
    local move = input:getActionVector2("Game/Move")
    local transform = self.gameObject:getTransform()
    if transform then
        local position = transform.position
        transform.position = Vector3(
            position.x + move.x * self.speed * dt,
            position.y + move.y * self.speed * dt,
            position.z)
    end
end

function PlayerController:onFixedUpdate(fixedDt)
end

function PlayerController:onFinalize()
end

return PlayerController
```

- `self` 为脚本实例，可通过 `self.xxx` 保存状态。
- `self.gameObject` 为脚本所在实体的 `GameObject` 门面。
- 支持 `onStart()`、`onUpdate(dt)`、`onFixedUpdate(fixedDt)`、`onFinalize()`。
- 组件脚本文件变化后会触发热重载：旧实例先执行 `onFinalize()`，随后重新加载并创建新实例。

### 调试日志

```lua
dodoe.logInfo("info")
dodoe.logWarn("warn")
dodoe.logError("error")
```

输出会写入引擎日志，前缀为 `Lua:`。

## World 与 Scene

`World` 是全局唯一对象，场景必须通过 `World` 获取：

```lua
local world = dodoe.getWorld()
local scene = world:getActiveScene()
local scene2 = world:getScene("ModelTest")
```

### World API

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否仍有效 |
| `getName()` | `string` | 世界名称 |
| `getActiveScene()` | `Scene\|nil` | 当前激活场景 |
| `getActiveSceneName()` | `string` | 当前激活场景名，无激活场景返回空串 |
| `getScene(name)` | `Scene\|nil` | 按名称查找场景 |
| `createScene(name)` | `Scene\|nil` | 创建或获取已有场景 |
| `deleteScene(name)` | | 删除已加载外的场景 |
| `loadScene(name)` | `Scene\|nil` | 加载场景 |
| `unloadScene(name)` | | 卸载场景 |
| `activateScene(name)` | | 激活场景 |
| `deactivateScene(name)` | | 取消激活场景 |
| `setActiveScene(scene)` | | 设置当前激活场景，传 `nil` 清空 |
| `saveActiveScene()` | `bool` | 刷新命令缓冲并保存当前激活场景 |
| `flushCommandBuffer()` | | 应用延迟命令缓冲 |

### Scene API

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否有效（场景未被删除且属于当前 World） |
| `getName()` | `string` | 场景名 |
| `setName(name)` | | 修改场景名 |
| `createEntity(name)` | `GameObject` | 创建实体并返回门面对象 |
| `findEntityByName(name)` | `GameObject\|nil` | 按 `IDComponent.name` 查找 |
| `findEntityByTag(tag)` | `GameObject\|nil` | 按 `TagComponent.tag` 查找 |
| `findEntitiesByTag(tag)` | `GameObject[]` | 查找所有匹配 tag 的实体 |
| `getEntities()` | `GameObject[]` | 获取场景全部实体 |
| `save()` | `bool` | 保存场景 |

> 场景不是全局单例；不要在脚本里缓存跨场景切换后的 `Scene` 句柄，使用前建议调用 `isValid()` 或重新通过 `world:getActiveScene()` 获取。

## GameObject 与组件

`Scene` 返回的实体是 Lua 层的 `GameObject` 门面：

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 实体是否存活 |
| `getName()` | `string` | 实体名称 |
| `getComponent(componentType)` | 组件实例\|nil | 获取组件读写代理 |
| `getTransform()` | `TransformComponent\|nil` | `getComponent(dodoe.components.TransformComponent)` 的快捷方式 |
| `destroy()` | `bool` | 销毁实体 |

通过 `dodoe.components.<组件类型>` 传入组件类型，例如：

```lua
local transform = entity:getComponent(dodoe.components.TransformComponent)
if transform then
    transform.position = Vector3(1, 2, 3)
    local p = transform.position
end
```

组件读写代理的属性由反射生成，字段名与 C++ 组件字段一致。实体销毁或组件不存在时 `getComponent` 返回 `nil`；已获取的代理在实体失效后读取返回默认值、写入无效。

内置数学类型可直接构造：

```lua
local v2 = Vector2(1, 2)
local v2i = Vector2i(1, 2)
local v3 = Vector3(1, 2, 3)
local v3i = Vector3i(1, 2, 3)
local v4 = Vector4(1, 2, 3, 4)
local v4i = Vector4i(1, 2, 3, 4)
local color = Color(1, 1, 1, 1)
```

## ResourceManager

通过 `dodoe.getResourceManager()` 获取，路径参数相对于项目资源目录：

```lua
local rm = dodoe.getResourceManager()
local texture = rm:loadTexture2D("Textures/grm.jpg")
if texture and texture:isValid() then
    local w, h = texture.width, texture.height
end
local mesh = rm:loadMesh("Models/Duck/Duck.gltf")
```

资源加载失败时返回 `nil`。

### 资源加载方法

| 方法 | 资源类型 |
|---|---|
| `loadTexture2D(path)` | `Texture2D` |
| `loadTextureCubemap(path)` | `TextureCubemap` |
| `loadSprite(path)` | `Sprite` |
| `loadMaterial(path)` | `Material` |
| `loadMesh(path)` | `Mesh` |
| `loadAudioClip(path)` | `AudioClip` |
| `loadAnim2DClip(path)` | `Anim2DClip` |
| `loadSkeleton(path)` | `Skeleton` |
| `loadAnimClip(path)` | `AnimClip` |
| `loadAnimatorController(path)` | `AnimatorController` |
| `loadTileset(path)` | `Tileset` |
| `loadPrefab(path)` | `Prefab` |
| `loadUIDocument(path)` | `UIDocument` |

### 资源对象

所有资源引用都支持：

- `isValid()`：资源对象是否有效
- `getName()`：对象名
- `getTypeName()`：对象类型名

额外属性：

| 资源类型 | 属性 |
|---|---|
| `Texture2D` / `TextureCubemap` | `width`、`height` |
| `TextureCubemap` | `faceSize` |
| `Sprite` | `pixelsPerUnit`、`atlasIndex`、`uvMinX`、`uvMinY`、`uvMaxX`、`uvMaxY`、`texture` |
| `Material` | `metallic`、`roughness`、`baseColorTexture` |
| `Mesh` | `meshName`、`isSkinned` |
| `AudioClip` | `durationSeconds`、`sampleRate`、`channelCount` |

## TimeSystem

```lua
local time = dodoe.getTimeSystem()
local dt = time:getDeltaTime()
time:setTimeScale(0.5)
```

| 方法 | 返回 | 说明 |
|---|---|---|
| `isValid()` | `bool` | 句柄是否有效 |
| `getDeltaTime()` | `number` | 缩放后的帧间隔（秒） |
| `getUnscaledDeltaTime()` | `number` | 未缩放的帧间隔（秒） |
| `getCurrentTime()` | `number` | 当前累计时间 |
| `getTimeScale()` | `number` | 时间缩放 |
| `setTimeScale(scale)` | | 设置时间缩放 |
| `getFps()` | `int` | 当前 FPS |
| `getTargetFps()` | `int` | 目标 FPS，`-1` 表示不限制 |
| `setTargetFps(fps)` | | 设置目标 FPS |
| `getSteadyTimeMs()` | `int` | 单调时钟毫秒 |
| `getSteadyTimeUs()` | `int` | 单调时钟微秒 |

## WindowManager 与 Window

```lua
local window = dodoe.getWindow()
local width, height = window:getWidth(), window:getHeight()
```

| 对象 | 方法 | 说明 |
|---|---|---|
| `WindowManager` | `isValid()` | 句柄是否有效 |
| `WindowManager` | `getWindow()` | 获取当前 `Window` 或 `nil` |
| `Window` | `isValid()` | 句柄是否有效 |
| `Window` | `isHostMode()` | 是否宿主嵌入模式 |
| `Window` | `getWidth()` / `getHeight()` | 逻辑尺寸 |
| `Window` | `getPixelSize()` | 帧缓冲像素尺寸 `Vector2i` |
| `Window` | `isMaximized()` | 是否最大化 |
| `Window` | `maximize()` / `restore()` | 最大化 / 还原 |
| `Window` | `setSize(width, height)` | 设置逻辑尺寸 |
| `Window` | `setPixelSize(width, height)` | 设置宿主模式像素尺寸 |

## InputManager

### 注册动作与绑定

```lua
local input = dodoe.getInputManager()

input:registerActionMap("Game")
input:registerAction("Game", "Move", dodoe.InputActionValueType.Axis2D)
input:registerAction("Game", "Jump", dodoe.InputActionValueType.Button)

input:bindKey2D("Game", "Move", dodoe.KeyCode.W, Vector2(0, 1))
input:bindKey2D("Game", "Move", dodoe.KeyCode.S, Vector2(0, -1))
input:bindKey2D("Game", "Move", dodoe.KeyCode.A, Vector2(-1, 0))
input:bindKey2D("Game", "Move", dodoe.KeyCode.D, Vector2(1, 0))
input:bindKey("Game", "Jump", dodoe.KeyCode.Space)
```

| 方法 | 说明 |
|---|---|
| `isValid()` | 句柄是否有效 |
| `registerActionMap(map_name, priority = 0)` | 注册动作映射 |
| `unregisterActionMap(map_name)` | 注销动作映射 |
| `setActionMapEnabled(map_name, enabled)` | 启用/禁用映射 |
| `setActionMapConsume(map_name, consume)` | 是否消费输入 |
| `pushInputContext(map_name)` / `popInputContext(map_name)` | 输入上下文栈 |
| `registerAction(map_name, action_name, value_type)` | 注册动作 |
| `bindKey(map_name, action_name, key, scale = 1)` | 绑定按键 |
| `bindKey2D(map_name, action_name, key, scale_vec2)` | 绑定 2D 按键输入 |
| `bindMouseButton(map_name, action_name, button, scale = 1)` | 绑定鼠标键 |
| `bindMouseDelta(map_name, action_name, scale = 1)` | 绑定鼠标位移 |
| `bindMouseWheel(map_name, action_name, scale = 1)` | 绑定滚轮 |
| `bindGamepadButton(map_name, action_name, button, device_id = 0, scale = 1)` | 绑定手柄按键 |
| `bindGamepadAxis(map_name, action_name, axis, device_id = 0, scale = 1)` | 绑定手柄轴 |
| `bindGamepadStick(map_name, action_name, stick_axis, device_id = 0, scale = 1)` | 绑定手柄摇杆 |
| `setBindingInteraction(map_name, action_name, interaction, hold_seconds = 0.5)` | 设置交互类型（Hold 等） |
| `setBindingTapParams(map_name, action_name, binding_index, tap_count, tap_window_seconds)` | 设置 Tap/MultiTap 参数 |
| `setBindingRepeatParams(map_name, action_name, binding_index, repeat_delay, repeat_rate)` | 设置 Repeat 参数 |
| `setBindingProcessor(map_name, action_name, binding_index, processor_type, a = 0, b = 1)` | 设置输入处理器 |
| `loadActionAsset(path)` | 加载输入动作资源 |
| `loadConfigOverrides(project_path, user_path)` | 加载配置覆盖 |
| `saveUserConfigOverrides(user_path)` | 保存用户配置覆盖 |
| `beginRebindSession(map_name, action_name, binding_index)` | 开始重绑定会话 |
| `cancelRebindSession()` / `isRebindSessionActive()` | 取消 / 查询重绑定会话 |

### 查询

动作名称支持完整 `"Map/Action"` 形式，也可使用当前上下文中的动作名。

```lua
if input:wasActionPressed("Game/Jump") then
    local v = input:getActionVector2("Game/Move")
end
local mouse = input:getMousePosition()
if input:isActionDownById(action_id) then ... end
```

- `findActionId(map_name, action_name)` / `findActionIdQualified("Map/Action")`
- `isActionDown(name)`、`wasActionPressed(name)`、`wasActionReleased(name)`
- `getActionAxis(name)`、`getActionVector2(name)`
- 按 ID 查询：`isActionDownById(id)`、`wasActionPressedById(id)`、`wasActionReleasedById(id)`、`getActionAxisById(id)`、`getActionVector2ById(id)`
- `getMousePosition()`、`getMouseDelta()`、`getMouseWheel()`
- `isGamepadConnected(device_id)`
- `isGamepadButtonDown(device_id, button)`、`isGamepadButtonPressed(...)`、`isGamepadButtonReleased(...)`
- `getGamepadAxis(device_id, axis)`

### 动作事件订阅

```lua
local sub = input:subscribe("Game/Jump", dodoe.InputActionPhase.Performed, function(event)
    dodoe.logInfo("jump: " .. event.action_name .. " phase=" .. tostring(event.phase))
end)

input:unsubscribe(sub)
```

- `subscribe(action_name, phase, callback)`：返回订阅 ID，失败返回 `0`
- `subscribeById(action_id, phase, callback)`
- `unsubscribe(subscription_id)`

`event` 为 `InputActionEvent`：

| 字段/方法 | 说明 |
|---|---|
| `action_id` | 动作 ID |
| `map_name` | 映射名 |
| `action_name` | 动作名 |
| `phase` | `InputActionPhase` |
| `readValueAsButton()` | 按按钮读取值 |
| `readValueAsAxis()` | 按 1D 轴读取值 |
| `readValueAsVector2()` | 按 2D 向量读取值 |

### 输入枚举

枚举同时位于全局与 `dodoe` 表下，例如 `dodoe.KeyCode.Space`：

- `KeyCode`：`Space`、`A`–`Z`、`D0`–`D9`、方向键、`F1`–`F25`、小键盘 `KP0`–`KP9`、修饰键等
- `MouseCode`：`None`、`Button0`–`Button7`、`ButtonLeft`、`ButtonMiddle`、`ButtonRight`
- `InputActionValueType`：`Button`、`Axis1D`、`Axis2D`
- `InputActionPhase`：`Waiting`、`Started`、`Performed`、`Canceled`
- `InputInteraction`：`Press`、`Hold`、`Tap`、`MultiTap`、`Chord`、`Toggle`、`Repeat`
- `GamepadButtonCode`：`A`、`B`、`X`、`Y`、`LB`、`RB`、`Back`、`Start`、`Guide`、`LeftStick`、`RightStick`、`DpadUp`、`DpadRight`、`DpadDown`、`DpadLeft`
- `GamepadAxisCode`：`LeftX`、`LeftY`、`RightX`、`RightY`、`LeftTrigger`、`RightTrigger`
- `InputProcessorType`：`DeadZone`、`Normalize`、`Scale`、`Invert`、`Clamp`

## 完整示例

```lua
-- main.lua
local state = { moving = false }

return {
    doStart = function()
        local input = dodoe.getInputManager()
        input:registerActionMap("Main")
        input:registerAction("Main", "Move", dodoe.InputActionValueType.Axis2D)
        input:bindKey2D("Main", "Move", dodoe.KeyCode.A, Vector2(-1, 0))
        input:bindKey2D("Main", "Move", dodoe.KeyCode.D, Vector2(1, 0))

        local world = dodoe.getWorld()
        local scene = world:getActiveScene()
        if scene then
            local player = scene:createEntity("Player")
            dodoe.logInfo("created " .. player:getName())
        end
    end,

    doUpdate = function(dt)
        local input = dodoe.getInputManager()
        local world = dodoe.getWorld()
        local scene = world:getActiveScene()
        if not scene then return end

        local player = scene:findEntityByName("Player")
        if not player then return end
        local transform = player:getTransform()
        if not transform then return end

        local move = input:getActionVector2("Main/Move")
        local position = transform.position
        transform.position = Vector3(
            position.x + move.x * 6.0 * dt,
            position.y + move.y * 6.0 * dt,
            position.z)
    end,

    doFinalize = function()
        local input = dodoe.getInputManager()
        if input then
            input:unregisterActionMap("Main")
        end
    end,
}
```
