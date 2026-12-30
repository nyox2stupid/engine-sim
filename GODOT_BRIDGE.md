# Godot UDP bridge

The normal Engine Simulator window and audio stay enabled. The app also listens on
UDP localhost port **27015** for Godot control packets.

## Packet format

Send an ASCII datagram to 127.0.0.1:27015:

~~~text
<throttle 0..1> <ignition 0|1> <starter 0|1> <gear> <clutch_pressure 0..1> <driven_wheel_omega_rad_s>
~~~

Gear is zero-based for forward gears (**0 = first gear**, **1 = second gear**,
etc.); **-1 = neutral**. Clutch pressure is **0 = disengaged** and
**1 = fully engaged**. Driven-wheel angular speed is the signed average rear-wheel speed in rad/s.

Example: `0.65 1 0 2 0.85 -42.0`

Four-field packets from the older bridge remain accepted as
`throttle ignition starter clutch_load_torque_nm`.

The simulator replies to the sender with:

~~~text
<rpm> <engine_clutch_torque_nm> <wheel_output_torque_nm>
~~~

RPM is the Engine Simulator crankshaft speed. The second value is engine-side
clutch torque; the third is that torque multiplied by the selected Engine
Simulator gear ratio and differential ratio. Godot uses the wheel-side torque
for its rear tires and retains the engine-side value for engine telemetry.

Godot must keep sending control packets. If no valid packet arrives for one
second, the bridge clears external loads and stops overriding the simulator's
normal GUI controls.

## Godot 4 example

Attach this to a Node. Send the function below each physics frame.

~~~gdscript
var engine_udp := PacketPeerUDP.new()
var engine_rpm := 0.0
var engine_torque := 0.0

func start_engine_sim_bridge() -> void:
    engine_udp.connect_to_host("127.0.0.1", 27015)

func send_engine_input(
    throttle: float,
    ignition: bool,
    starter: bool,
    gear: int,
    clutch_pressure: float,
    driven_wheel_omega: float
) -> void:
    var packet := "%f %d %d %d %f %f" % [
        clampf(throttle, 0.0, 1.0),
        int(ignition),
        int(starter),
        gear,
        clampf(clutch_pressure, 0.0, 1.0),
        driven_wheel_omega
    ]
    engine_udp.put_packet(packet.to_ascii_buffer())

    while engine_udp.get_available_packet_count() > 0:
        var reply := engine_udp.get_packet().get_string_from_ascii().split(" ")
        if reply.size() >= 2:
            engine_rpm = reply[0].to_float()
            engine_torque = reply[1].to_float()
~~~

The Engine Simulator executable should be launched separately with its working
directory set to the build directory so its relative asset path resolves to
../assets/main.mr.

The Windows CI workflow uploads the Release executable as the
engine-sim-windows artifact.
