local DesktopPet = dodoe.ScriptBehaviour:extend()

local MAX_ENERGY = 100.0
local MOVE_DRAIN = 3.0
local IDLE_DRAIN = 0.35
local SLEEP_RECOVER = 16.0
local WALK_SPEED = 2.2
local KEY_SPEED = 4.5
local FOLLOW_SPEED = 5.0
local FOLLOW_DISTANCE = 1.6
local IDLE_WANDER_DELAY = 3.5
local DRAG_THRESHOLD = 0.35
local PET_HALF_WIDTH = 4.72
local PET_HALF_HEIGHT = 4.46
local EPSILON = 0.0001

function DesktopPet:onStart()
    self.transform = self.gameObject:getTransform()
    self.energy = MAX_ENERGY
    self.affection = 0
    self.sleeping = false
    self.dragging = false
    self.drag_moved = false
    self.drag_offset_x = 0.0
    self.drag_offset_y = 0.0
    self.drag_start_x = 0.0
    self.drag_start_y = 0.0
    self.target_x = nil
    self.target_y = nil
    self.follow_cursor = false
    self.idle_timer = 0.0

    local time = dodoe.getTimeSystem()
    local seed = time and time:getSteadyTimeMs() or 1
    math.randomseed(seed % 2147483647)

    local input = dodoe.getInputManager()
    input:registerActionMap("DesktopPet")
    input:registerAction("DesktopPet", "Move", dodoe.InputActionValueType.Axis2D)
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.W, Vector2(0, 1))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.S, Vector2(0, -1))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.A, Vector2(-1, 0))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.D, Vector2(1, 0))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.Up, Vector2(0, 1))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.Down, Vector2(0, -1))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.Left, Vector2(-1, 0))
    input:bindKey2D("DesktopPet", "Move", dodoe.KeyCode.Right, Vector2(1, 0))
    input:registerAction("DesktopPet", "Primary", dodoe.InputActionValueType.Button)
    input:bindMouseButton("DesktopPet", "Primary", dodoe.MouseCode.ButtonLeft)
    input:registerAction("DesktopPet", "Secondary", dodoe.InputActionValueType.Button)
    input:bindMouseButton("DesktopPet", "Secondary", dodoe.MouseCode.ButtonRight)
    input:registerAction("DesktopPet", "Follow", dodoe.InputActionValueType.Button)
    input:bindKey("DesktopPet", "Follow", dodoe.KeyCode.F)
    input:registerAction("DesktopPet", "Sleep", dodoe.InputActionValueType.Button)
    input:bindKey("DesktopPet", "Sleep", dodoe.KeyCode.X)
    input:pushInputContext("DesktopPet")

    dodoe.logInfo("[DesktopPet] ready: WASD/Arrows move, drag with left mouse, click to pet, right click to walk, F follow cursor, X sleep")
end

function DesktopPet:getBounds()
    local camera_x = 0.0
    local camera_y = 0.0
    local zoom = 1.0
    local aspect = 16.0 / 9.0
    local window_width = 1600.0
    local window_height = 900.0

    local world = dodoe.getWorld()
    local scene = world and world:getActiveScene() or nil
    local camera = scene and scene:findEntityByTag("PrimaryCamera") or nil
    if camera then
        local transform = camera:getComponent(dodoe.components.TransformComponent)
        if transform then
            local position = transform.position
            camera_x = position.x
            camera_y = position.y
        end
        local camera_component = camera:getComponent(dodoe.components.CameraComponent)
        if camera_component and camera_component.zoom > 0.01 then
            zoom = camera_component.zoom
        end
    end

    local window = dodoe.getWindow()
    if window and window:isValid() then
        local width = window:getWidth()
        local height = window:getHeight()
        if width > 0 and height > 0 then
            window_width = width
            window_height = height
        end
        local pixel = window:getPixelSize()
        if pixel.x > 0 and pixel.y > 0 then
            aspect = pixel.x / pixel.y
        end
    end

    local half_height = 180.0 / zoom
    local half_width = half_height * aspect
    local scale = self.transform.scale
    local margin_x = PET_HALF_WIDTH * math.abs(scale.x)
    local margin_y = PET_HALF_HEIGHT * math.abs(scale.y)
    return {
        cam_x = camera_x,
        cam_y = camera_y,
        half_w = half_width,
        half_h = half_height,
        width = window_width,
        height = window_height,
        min_x = camera_x - half_width + margin_x,
        max_x = camera_x + half_width - margin_x,
        min_y = camera_y - half_height + margin_y,
        max_y = camera_y + half_height - margin_y,
    }
end

function DesktopPet:clampPosition(x, y, bounds)
    if x < bounds.min_x then x = bounds.min_x end
    if x > bounds.max_x then x = bounds.max_x end
    if y < bounds.min_y then y = bounds.min_y end
    if y > bounds.max_y then y = bounds.max_y end
    return x, y
end

function DesktopPet:setPosition(x, y, bounds)
    x, y = self:clampPosition(x, y, bounds)
    local position = self.transform.position
    self.transform.position = Vector3(x, y, position.z)
end

function DesktopPet:screenToWorld(mouse, bounds)
    if bounds.width <= 0 or bounds.height <= 0 then
        return bounds.cam_x, bounds.cam_y
    end
    local ndc_x = mouse.x / bounds.width * 2.0 - 1.0
    local ndc_y = 1.0 - mouse.y / bounds.height * 2.0
    return bounds.cam_x + ndc_x * bounds.half_w, bounds.cam_y + ndc_y * bounds.half_h
end

function DesktopPet:isPointOnPet(world_x, world_y)
    local position = self.transform.position
    local scale = self.transform.scale
    local half_w = PET_HALF_WIDTH * math.abs(scale.x)
    local half_h = PET_HALF_HEIGHT * math.abs(scale.y)
    return math.abs(world_x - position.x) <= half_w and math.abs(world_y - position.y) <= half_h
end

function DesktopPet:setSleeping(sleeping)
    if self.sleeping == sleeping then
        return
    end
    self.sleeping = sleeping
    if sleeping then
        self.target_x = nil
        self.target_y = nil
        self.follow_cursor = false
        self.idle_timer = 0.0
        dodoe.logInfo("[DesktopPet] fell asleep")
    else
        dodoe.logInfo("[DesktopPet] woke up")
    end
end

function DesktopPet:pet()
    self.affection = self.affection + 1
    self.energy = math.min(MAX_ENERGY, self.energy + 2.0)
    dodoe.logInfo("[DesktopPet] petted, affection=" .. self.affection)
end

function DesktopPet:updateEnergy(dt, moving)
    if self.sleeping then
        self.energy = math.min(MAX_ENERGY, self.energy + SLEEP_RECOVER * dt)
        if self.energy >= MAX_ENERGY then
            self:setSleeping(false)
        end
        return
    end
    if moving then
        self.energy = self.energy - MOVE_DRAIN * dt
    else
        self.energy = self.energy - IDLE_DRAIN * dt
    end
    if self.energy <= 0.0 then
        self.energy = 0.0
        if not self.dragging then
            self:setSleeping(true)
        end
    end
end

function DesktopPet:moveToward(target_x, target_y, speed, dt, bounds)
    local position = self.transform.position
    local dx = target_x - position.x
    local dy = target_y - position.y
    local distance = math.sqrt(dx * dx + dy * dy)
    if distance <= EPSILON then
        return false
    end
    local step = speed * dt
    if step >= distance then
        self:setPosition(target_x, target_y, bounds)
    else
        self:setPosition(position.x + dx / distance * step,
                          position.y + dy / distance * step, bounds)
    end
    return true
end

function DesktopPet:pickWanderTarget(bounds)
    if bounds.min_x >= bounds.max_x or bounds.min_y >= bounds.max_y then
        return 0.0, 0.0
    end
    local x = bounds.min_x + math.random() * (bounds.max_x - bounds.min_x)
    local y = bounds.min_y + math.random() * (bounds.max_y - bounds.min_y)
    return x, y
end

function DesktopPet:onUpdate(dt)
    if not self.transform then
        return
    end
    local input = dodoe.getInputManager()
    if not input or not input:isValid() then
        return
    end
    local bounds = self:getBounds()
    local mouse = input:getMousePosition()
    local mouse_x, mouse_y = self:screenToWorld(mouse, bounds)
    local position = self.transform.position

    if input:wasActionPressed("DesktopPet/Sleep") then
        self:setSleeping(not self.sleeping)
        self.idle_timer = 0.0
    end

    if input:wasActionPressed("DesktopPet/Primary") then
        if self:isPointOnPet(mouse_x, mouse_y) then
            self:setSleeping(false)
            self.dragging = true
            self.drag_moved = false
            self.drag_start_x = position.x
            self.drag_start_y = position.y
            self.drag_offset_x = position.x - mouse_x
            self.drag_offset_y = position.y - mouse_y
            self.target_x = nil
            self.target_y = nil
            self.follow_cursor = false
            self.idle_timer = 0.0
        end
    end

    if self.dragging then
        if input:isActionDown("DesktopPet/Primary") then
            local next_x = mouse_x + self.drag_offset_x
            local next_y = mouse_y + self.drag_offset_y
            self:setPosition(next_x, next_y, bounds)
            local current = self.transform.position
            local moved_x = current.x - self.drag_start_x
            local moved_y = current.y - self.drag_start_y
            if moved_x * moved_x + moved_y * moved_y >= DRAG_THRESHOLD * DRAG_THRESHOLD then
                self.drag_moved = true
            end
        else
            self.dragging = false
            if not self.drag_moved then
                self:pet()
            end
            self.idle_timer = 0.0
        end
        return
    end

    if input:wasActionPressed("DesktopPet/Secondary") then
        self:setSleeping(false)
        self.follow_cursor = false
        self.target_x, self.target_y = self:clampPosition(mouse_x, mouse_y, bounds)
        self.idle_timer = 0.0
        dodoe.logInfo("[DesktopPet] walking to target")
    end

    if input:wasActionPressed("DesktopPet/Follow") then
        self.follow_cursor = not self.follow_cursor
        self.target_x = nil
        self.target_y = nil
        self.idle_timer = 0.0
        if self.follow_cursor then
            self:setSleeping(false)
        end
        dodoe.logInfo(self.follow_cursor and "[DesktopPet] following cursor" or "[DesktopPet] stopped following cursor")
    end

    local move = input:getActionVector2("DesktopPet/Move")
    local move_length = math.sqrt(move.x * move.x + move.y * move.y)
    if move_length > EPSILON then
        self:setSleeping(false)
        self.follow_cursor = false
        self.target_x = nil
        self.target_y = nil
        self.idle_timer = 0.0
        self:setPosition(position.x + move.x / move_length * KEY_SPEED * dt,
                         position.y + move.y / move_length * KEY_SPEED * dt, bounds)
        self:updateEnergy(dt, true)
        return
    end

    if self.sleeping then
        self:updateEnergy(dt, false)
        return
    end

    if self.follow_cursor then
        local dx = mouse_x - position.x
        local dy = mouse_y - position.y
        local distance = math.sqrt(dx * dx + dy * dy)
        local moving = false
        if distance > FOLLOW_DISTANCE then
            self:moveToward(mouse_x, mouse_y, FOLLOW_SPEED, dt, bounds)
            moving = true
        end
        self:updateEnergy(dt, moving)
        return
    end

    if self.target_x ~= nil and self.target_y ~= nil then
        local dx = self.target_x - position.x
        local dy = self.target_y - position.y
        local distance = math.sqrt(dx * dx + dy * dy)
        if distance <= 0.15 then
            self:setPosition(self.target_x, self.target_y, bounds)
            self.target_x = nil
            self.target_y = nil
            self.idle_timer = 0.0
            self:updateEnergy(dt, false)
        else
            self:moveToward(self.target_x, self.target_y, WALK_SPEED, dt, bounds)
            self:updateEnergy(dt, true)
        end
        return
    end

    self.idle_timer = self.idle_timer + dt
    if self.idle_timer >= IDLE_WANDER_DELAY then
        self.target_x, self.target_y = self:pickWanderTarget(bounds)
        self.idle_timer = 0.0
        self:updateEnergy(dt, false)
        return
    end
    self:updateEnergy(dt, false)
end

function DesktopPet:onFixedUpdate(fixedDt)
end

function DesktopPet:onFinalize()
    local input = dodoe.getInputManager()
    if input and input:isValid() then
        input:popInputContext("DesktopPet")
        input:unregisterActionMap("DesktopPet")
    end
    self.transform = nil
end

return DesktopPet
