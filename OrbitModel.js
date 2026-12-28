.pragma library

var MU_EARTH = 7200
var MU_MARS = 4300
var REQUIRED_FUEL_FOR_MARS = 82
var THRUST_FORCE = 16
var FUEL_PER_SECOND = 1.45
var CHARGE_PER_SECOND = 0.42
var SOLAR_CHARGE_PER_SECOND = 0.34
var NEXT_DEBRIS_ID = 1

var PARTS = {
  cpu: { label: "CPU", mass: 5.2, rarity: "common", color: "cyan" },
  battery: { label: "Battery", mass: 7.8, rarity: "uncommon", color: "yellow" },
  solar: { label: "Solar panel", mass: 6.4, rarity: "uncommon", color: "blue" },
  insulation: { label: "Insulation", mass: 3.1, rarity: "rare", color: "magenta" },
  thruster: { label: "Thruster", mass: 8.5, rarity: "uncommon", color: "orange" },
  collector: { label: "Collection port", mass: 4.0, rarity: "common", color: "green" }
}

function clamp(value, low, high) {
  return Math.max(low, Math.min(high, value))
}

function distance(a, b) {
  var dx = a.x - b.x
  var dy = a.y - b.y
  return Math.sqrt(dx * dx + dy * dy)
}

function makePart(kind, health, rarity) {
  var spec = PARTS[kind]
  return {
    kind: kind,
    health: clamp(Math.round(health), 1, 100),
    rarity: rarity || spec.rarity,
    mass: spec.mass,
    serial: Math.floor(Math.random() * 9000) + 1000
  }
}

function starterParts() {
  return [
    makePart("cpu", 92), makePart("battery", 88), makePart("solar", 84),
    makePart("insulation", 78), makePart("thruster", 86), makePart("collector", 94)
  ]
}

function newGame() {
  NEXT_DEBRIS_ID = 1
  var radius = 180
  var mu = MU_EARTH
  return {
    running: false,
    ended: false,
    time: 0,
    planet: "EARTH",
    mu: mu,
    planetRadius: 62,
    position: { x: radius, y: 0 },
    velocity: { x: 0, y: Math.sqrt(mu / radius) },
    parts: starterParts(),
    inventory: [],
    debris: [],
    trail: [],
    fuel: 48,
    fuelCapacity: 100,
    charge: 78,
    health: 100,
    scrap: 0,
    partsRecovered: 0,
    satellitesBuilt: 1,
    launchCount: 0,
    spawnClock: 0,
    message: "PRESS SPACE TO START",
    messageTime: 5
  }
}

function partCount(parts, kind) {
  var count = 0
  for (var i = 0; i < parts.length; i++) if (parts[i].kind === kind) count++
  return count
}

function stats(game) {
  var mass = 12
  var thrustHealth = 0
  var solarHealth = 0
  var cpuHealth = 0
  var batteryHealth = 0
  var insulationHealth = 0
  for (var i = 0; i < game.parts.length; i++) {
    var p = game.parts[i]
    mass += p.mass * (0.45 + p.health / 180)
    if (p.kind === "thruster") thrustHealth += p.health
    if (p.kind === "solar") solarHealth += p.health
    if (p.kind === "cpu") cpuHealth += p.health
    if (p.kind === "battery") batteryHealth += p.health
    if (p.kind === "insulation") insulationHealth += p.health
  }
  var thrusters = Math.max(1, partCount(game.parts, "thruster"))
  var collectors = Math.max(1, partCount(game.parts, "collector"))
  return {
    mass: mass,
    thrust: THRUST_FORCE * (0.45 + (thrustHealth / thrusters) / 180),
    captureRadius: 13 + (collectors - 1) * 5 + Math.floor(cpuHealth / 55),
    solarRate: SOLAR_CHARGE_PER_SECOND * (solarHealth / Math.max(1, partCount(game.parts, "solar")) / 80),
    batteryCapacity: 40 + batteryHealth * 0.6,
    insulation: insulationHealth / Math.max(1, partCount(game.parts, "insulation"))
  }
}

function setMessage(game, text, seconds) {
  game.message = text
  game.messageTime = seconds || 2.5
}

function randomPart(game) {
  // Higher-value parts remain scarce, while Mars offers a modest rarity bump.
  var roll = Math.random() + (game.planet === "MARS" ? 0.12 : 0)
  var kind
  var rarity
  if (roll > 1.08) { kind = "insulation"; rarity = "rare" }
  else if (roll > 0.81) {
    var uncommon = ["battery", "solar", "thruster"]
    kind = uncommon[Math.floor(Math.random() * uncommon.length)]
    rarity = "uncommon"
  } else {
    var common = ["cpu", "collector", "collector"]
    kind = common[Math.floor(Math.random() * common.length)]
    rarity = "common"
  }
  var health = 24 + Math.floor(Math.random() * 77)
  return makePart(kind, health, rarity)
}

function spawnDebris(game) {
  var angle = Math.random() * Math.PI * 2
  var radius = 115 + Math.random() * 175
  var fuelChance = game.planet === "MARS" ? 0.16 : 0.12
  var partChance = game.planet === "MARS" ? 0.28 : 0.20
  var roll = Math.random()
  var trafficChance = game.planet === "MARS" ? 0.25 : 0
  var kind = roll < trafficChance ? "traffic" : (roll < trafficChance + fuelChance ? "fuel" : (roll < trafficChance + fuelChance + partChance ? "part" : "scrap"))
  var mu = game.mu
  var orbitalSpeed = Math.sqrt(mu / radius) * (Math.random() < 0.5 ? -1 : 1)
  game.debris.push({
    id: NEXT_DEBRIS_ID++,
    kind: kind,
    part: kind === "part" ? randomPart(game) : null,
    value: kind === "scrap" ? (1 + Math.floor(Math.random() * 3)) : 0,
    x: Math.cos(angle) * radius,
    y: Math.sin(angle) * radius,
    vx: -Math.sin(angle) * orbitalSpeed,
    vy: Math.cos(angle) * orbitalSpeed,
    radius: kind === "part" ? 7 : (kind === "traffic" ? 9 : 5),
    age: 0
  })
}

function burn(game, dx, dy, seconds) {
  if (!game.running || game.ended) return false
  var length = Math.sqrt(dx * dx + dy * dy)
  if (length < 0.01) return false
  var s = stats(game)
  if (game.fuel <= 0.05 || game.charge <= 0.05) return false
  dx /= length
  dy /= length
  var duration = Math.min(seconds, 0.08)
  var available = Math.min(1, game.fuel / (FUEL_PER_SECOND * duration), game.charge / (CHARGE_PER_SECOND * duration))
  var actual = duration * available
  // F = ma: added hardware makes a fixed thruster burn less effective.
  var acceleration = s.thrust / Math.max(1, s.mass)
  game.velocity.x += dx * acceleration * actual
  game.velocity.y += dy * acceleration * actual
  game.fuel = Math.max(0, game.fuel - FUEL_PER_SECOND * actual)
  game.charge = Math.max(0, game.charge - CHARGE_PER_SECOND * actual)
  return actual > 0
}

function collectDebris(game, item, itemIndex, s) {
  if (item.kind === "scrap") {
    game.scrap += item.value
    game.charge = Math.min(s.batteryCapacity, game.charge + 2.5)
    setMessage(game, "+" + item.value + " SCRAP  /  CAPACITOR +2.5", 1.4)
  } else if (item.kind === "fuel") {
    game.fuel = Math.min(game.fuelCapacity, game.fuel + 15)
    setMessage(game, "PROPELLANT +15", 1.8)
  } else if (item.kind === "part") {
    game.inventory.push(item.part)
    game.partsRecovered++
    setMessage(game, "RECOVERED " + PARTS[item.part.kind].label.toUpperCase() + " / " + item.part.health + "%", 2.4)
  }
  game.debris.splice(itemIndex, 1)
}

function update(game, dt, controls) {
  if (!game.running || game.ended) return
  dt = clamp(dt, 0, 0.05)
  game.time += dt
  game.messageTime = Math.max(0, game.messageTime - dt)
  var s = stats(game)

  var dx = (controls.right ? 1 : 0) - (controls.left ? 1 : 0)
  var dy = (controls.down ? 1 : 0) - (controls.up ? 1 : 0)
  if (dx || dy) burn(game, dx, dy, dt)

  var r = Math.max(1, Math.sqrt(game.position.x * game.position.x + game.position.y * game.position.y))
  var gravity = game.mu / (r * r)
  game.velocity.x += (-game.position.x / r) * gravity * dt
  game.velocity.y += (-game.position.y / r) * gravity * dt
  game.position.x += game.velocity.x * dt
  game.position.y += game.velocity.y * dt

  game.charge = Math.min(s.batteryCapacity, game.charge + s.solarRate * dt)
  game.spawnClock += dt
  var startingInterval = game.planet === "MARS" ? 0.95 : 1.45
  var minimumInterval = game.planet === "MARS" ? 0.55 : 0.78
  var spawnInterval = Math.max(minimumInterval, startingInterval - game.time * 0.002)
  if (game.spawnClock >= spawnInterval) {
    game.spawnClock = 0
    spawnDebris(game)
  }

  for (var i = game.debris.length - 1; i >= 0; i--) {
    var item = game.debris[i]
    var dr = Math.max(1, Math.sqrt(item.x * item.x + item.y * item.y))
    var dg = game.mu / (dr * dr)
    item.vx += (-item.x / dr) * dg * dt
    item.vy += (-item.y / dr) * dg * dt
    item.x += item.vx * dt
    item.y += item.vy * dt
    item.age += dt
    var gap = distance(game.position, item)
    if (item.kind !== "traffic" && gap < s.captureRadius + item.radius) {
      collectDebris(game, item, i, s)
    } else if (gap < 11 + item.radius) {
      game.health -= item.kind === "part" ? 11 : 7
      var damage = game.parts.length > 0 ? (100 - s.insulation) * 0.018 : 1.8
      var damagedPart = game.parts[Math.floor(Math.random() * game.parts.length)]
      damagedPart.health = clamp(damagedPart.health - damage, 1, 100)
      setMessage(game, "IMPACT // HULL " + Math.max(0, Math.round(game.health)) + "%", 1.5)
      game.debris.splice(i, 1)
    } else if (item.age > 70 || dr > 430) {
      game.debris.splice(i, 1)
    }
  }

  if (game.position.x * game.position.x + game.position.y * game.position.y < game.planetRadius * game.planetRadius) {
    game.health -= 18 * dt
    setMessage(game, "LOW ORBIT // COUNTERBURN", 1.2)
  }
  if (game.health <= 0) {
    game.health = 0
    game.running = false
    game.ended = true
    setMessage(game, "CRAFT LOST // PRESS R TO REDEPLOY", 1000)
  }

  if (game.time > 20 && game.time % 30 < dt) {
    setMessage(game, "ORBITAL DEBRIS DENSITY INCREASING", 2.2)
  }
  game.trail.push({ x: game.position.x, y: game.position.y })
  if (game.trail.length > 70) game.trail.shift()
}

function assemble(game) {
  var needed = ["cpu", "battery", "solar", "insulation", "thruster", "collector"]
  var selected = []
  for (var n = 0; n < needed.length; n++) {
    var found = -1
    for (var i = 0; i < game.inventory.length; i++) {
      if (game.inventory[i].kind === needed[n]) { found = i; break }
    }
    if (found < 0) {
      setMessage(game, "ASSEMBLY NEEDS CPU / BATTERY / SOLAR / INSULATION / THRUSTER / PORT", 3)
      return false
    }
    selected.push(game.inventory.splice(found, 1)[0])
  }
  game.parts = selected
  game.health = 100
  game.charge = Math.min(stats(game).batteryCapacity, game.charge + 24)
  game.satellitesBuilt++
  setMessage(game, "SATELLITE ASSEMBLED // MASS " + stats(game).mass.toFixed(1) + " KG", 3)
  return true
}

function launchMars(game) {
  if (!game.running || game.ended) return false
  if (game.planet === "MARS") {
    setMessage(game, "MARS ORBIT // NO RETURN WINDOW YET", 2)
    return false
  }
  if (game.fuel < REQUIRED_FUEL_FOR_MARS) {
    setMessage(game, "TRANSFER ABORT // NEED " + REQUIRED_FUEL_FOR_MARS + " FUEL", 2.4)
    return false
  }
  game.fuel -= REQUIRED_FUEL_FOR_MARS
  game.planet = "MARS"
  game.mu = MU_MARS
  game.planetRadius = 52
  game.position = { x: 168, y: 0 }
  game.velocity = { x: 0, y: Math.sqrt(game.mu / 168) }
  game.trail = []
  game.debris = []
  game.launchCount++
  setMessage(game, "MARS TRANSFER COMPLETE // STAY CLEAR OF STARLINT", 4)
  return true
}

