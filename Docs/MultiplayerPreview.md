# Eldermere The Accursed — Multiplayer Technical Preview v0.0.1

Private two-person Windows test only. Give the same ZIP and checksum to one trusted guest over a private channel. Extract everything to a short writable local folder and run **Play Multiplayer.cmd**. If the Microsoft runtime is missing, install the included Unreal prerequisites. No editor, Steam account or dedicated server is needed. The host must remain in the game.

## Getting together

1. Select **Host Multiplayer**. Choose a test name and click the bond selector for Void or Crimson. A new name makes a new already-escaped test character. Reuse the same name and bond for that local map history. A name fixes the bond on first successful admission. This does not import campaign characters.
2. Choose a session name and two places including the host. UDP 7777 is the default. For LAN or a private VPN leave automatic forwarding off. For direct internet hosting, enable the UPnP button only if you administer the router and agree to exposing the selected UDP port. Then open the session.
3. Press Esc. Copy the LAN address for a local connection, or use your VPN adapter's IPv4 address and game port for a private VPN. For UPnP wait for the router result. Copy the external address only after verification. Copy the separate private invite key and send it privately. Clear the clipboard afterwards. Never post these details or unredacted logs.
4. The guest chooses **Join Multiplayer**, enters their own test name and bond, pastes the host IPv4 and port plus invite key, and connects. Verify both names in Esc. An actual guest connection from another network is the test for Internet reachability.
5. Esc opens session controls without pausing the world. Leave or end the session from there before closing. Rejoining a running host uses the same key. Rehosting creates a new key. There is no host migration.

## Controls and checks

Click or hold left mouse to travel. Scroll to change camera distance. Space dodges towards the pointer. Aim at a beast and use right mouse, Q or 1. Hold to sustain Sanguine Drain and release to cancel. Void uses Void Bolt and Void Hunger. Crimson uses Sanguine Drain and Forbidden Vitality. Test beasts guard the road north of the settlement. They return after defeat. Fallen players recover at the settlement.

G opens the north-up chart. Drag with left mouse, scroll to zoom and Home to centre. Change G to Tab in the session panel. Party indicators do not reveal terrain. Try travelling together and then separating, dodging at the same time, attacking the same target and reconnecting. Report build, role, connection type, which bond, steps, expected outcome, actual outcome and any visible stutter. Crop addresses and omit invitation keys.

## Connection help

- Prefer LAN or a private VPN. If several adapters exist, check the selected interface address. Use IPv4. Keep Windows Firewall enabled. Allow the game only on the appropriate trusted network. No automatic firewall changes are made.
- Check that both builds match, one place is free, and the host has not restarted. Try a different unused UDP port on both ends if in use.
- Windows UPnP discovery or router UPnP may be disabled. Some gateways allow permanent rules only or cannot report ownership. The preview requests a ten-minute renewable UDP lease, checks endpoint and unique description and only attempts deletion of that owned entry. After a crash or failed cleanup, check the router for the matching ETA- entry. Router verification alone cannot establish reachability.
- If authorised, manually forward only the selected UDP port to the host's LAN IPv4 and remove that specific manual rule yourself afterwards. For double NAT or carrier NAT use a private VPN instead. An external guest must test from outside the LAN because routers may not support NAT loopback.
- Development build for trusted private tests. Invite authentication is not encrypted game transport or protection against hostile peers and denial of service. No public matchmaking. Use a trusted encrypted VPN on untrusted networks. Local profiles and logs are under Profiles next to this launcher. Combat state is temporary. Single-player builds and saves remain separate.
