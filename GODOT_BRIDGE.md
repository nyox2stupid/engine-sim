# Godot UDP bridge

The normal Engine Simulator window and audio stay enabled. The app also listens on
UDP localhost port **27015** for Godot control packets.

## Packet format

Send an ASCII datagram to `127.0.0.1:27015`:

```text
<throttle 0..1> <ignition 0|1> <starter 0|1>
```

Example: `0.65 1 0`

The simulator replies to the sender with:

```text
<rpm> <torque>
```

RPM is the engine speed. Torque is Engine Simulator's filtered dynamometer torque
(in its internal SI torque units, N·m). It is most useful when the simulator's
dynamometer is enabled.

Godot must keep sending control packets. If no valid packet arrives for one
second, the bridge stops overriding the simulator's normal GUI controls.

## Godot 4 example

Attach this to a Node. Call `start_engine_sim()` once, then call
`send_engine_input(throttle, ignition, starter)` each physics frame.

```gdscript
var engine_sim_pid := -1
var engine_udp := PacketPeerUDP.new()
var engine_rpm := 0.0
var engine_torque := 0.0

func start_engine_sim() -> void:
    engine_sim_pid = OS.create_process(
        ProjectSettings.globalize_path("res://engine_sim/engine-sim-app.exe"),
        []
    )
    engine_udp.bind(0, "127.0.0.1")
    engine_udp.set_dest_address("127.0.0.1", 27015)

func send_engine_input(throttle: float, ignition: bool, starter: bool) -> void:
    var packet := "%f %d %d" % [
        clampf(throttle, 0.0, 1.0),
        int(ignition),
        int(starter)
    ]
    engine_udp.put_packet(packet.to_utf8_buffer())

    while engine_udp.get_available_packet_count() > 0:
        var reply := engine_udp.get_packet().get_string_from_utf8().split(" ")
        if reply.size() >= 2:
            engine_rpm = reply[0].to_float()
            engine_torque = reply[1].to_float()
```

Put the built Engine Simulator executable and its required assets/dependencies
where the path above points. The default engine script remains
`assets/main.mr`.

The Windows CI workflow uploads the Release executable as the `engine-sim-windows` artifact.
