# C-Host developer guide – English

## IPv6 after a Wi-Fi reconnection in 0.2.191 (sequence 393)

C-Host requests IPv6 again when it recreates the Wi-Fi interface if IPv6 was previously enabled. IPv4 may be reachable before a global IPv6 address is available. If the address changes, fetch the host list again and use the current `timingUrl`. The API is unchanged. [Test results in German](PRUEFSTAND.md)

## Audio and driver cockpit in 0.2.190

The new audio settings and expandable cockpit use existing race data in the browser. The external timing API is unchanged. [Test results in German](PRUEFSTAND.md)

## Wi-Fi recovery in 0.2.189

If the host loses its IPv4 address while still connected to Wi-Fi, it requests an address again after eight seconds. After a total of 20 seconds without an address, it tries to reconnect to Wi-Fi. The timing API is unchanged. [Test results in German](PRUEFSTAND.md)

## Find a C-Host HTTPS address by account

Your backend identifies your site with its P12 certificate. The user signs in
to SilentServer via Discord, Google or another available method using the
account that owns the device under **Meine Hosts**. Signing in to your site
via Discord alone does not grant access. There is no lookup by Discord ID.

Send `start`, `exchange` and `list` to
`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host`
over mutual TLS. Keep the token on the backend. Let the user select a `hostId`
from the current list. Pass its complete `timingUrl` to `ChostClient`.
The [browser example](timing-address.mjs) retries temporary list failures
and waits for a pending HTTPS address. Never derive it from `url` or switch
devices if the selected ID disappears. [Login and JSON examples in German](HOST-VERKNUEPFUNG.md)

## Driving assists for challenges · 0.2.188

Check for `own-driving-settings-control-v1` in the `features` returned by `GET /timing/v2/info`. With external timing active, use `timing.read` and `race.control` on the leading host. For a challenge without steering or braking assists, apply the following settings **before drivers join**.

```js
if (!host.info.features?.includes('own-driving-settings-control-v1')) {
  throw Error('C-Host 0.2.188 or later required');
}
const before = await host.acquire();
if (!before.canConfigure) throw Error('Wait for the lobby to empty');
const state = await host.configure({
  driving: {allowOwnDrivingSettings: false, steeringAssist: 0, brakeAssist: 0}
}, before.revision);
const driving = state.configuration.driving;
if (driving.allowOwnDrivingSettings !== false ||
    driving.steeringAssist !== 0 || driving.brakeAssist !== 0) {
  throw Error('Check assists before starting');
}
```

Read `configuration.driving.allowOwnDrivingSettings` in the director response. The factory default `false` enforces the host settings, including any assists enabled there. Set it to `true` to allow individual setups. Omitted fields keep their values. Only JSON booleans are accepted. The setting persists across reboots and release of control. With an occupied lobby use `{defer: true}` as the third argument or wait. Check the revision and the applied values again before starting. A queued change is still pending.

In the `clients` profile, `reportedSettings` is the original report or `null`. Check `effectiveSettings` and `settingsAuthority` for the actual values. A valid personal setup yields `driver` when allowed. Otherwise the host supplies the settings (`host`). The local run file records individual steering and braking assists in `effectiveDrivingAssists`. Neither the switch nor the assists are covered by `signed-results-v1`.

Firmware 0.2.169–0.2.187 omits the switch when disabled. Only the owner can change it locally. A remote change returns `403 own_driving_settings_read_only`. Omit the field for earlier firmware. [Details in German](README.md#fahrhilfen-für-challenges-ab-02188) · [Test report](PRUEFSTAND.md)

## Wi-Fi start lights over UDP unicast · 0.2.187

[Full protocol in German](WLAN-STARTAMPEL.md) · [ESP32 receiver](ChostAmpel/ChostAmpel.ino)

Save one receiver IPv4 address under **Timing → WLAN-Startampel** (`/track-light`). On a trusted local subnet the host sends one JSON object per datagram to UDP port `5017`. Commands are `prepare`, `red`, `yellow`, `green` and `off`. The colour test starts only after successful preparation.

```json
{"type":"chost.light","v":1,"boot":123,"seq":1,"color":"prepare","time":1800000000}
```

Reply from port `5017` to the sender’s IP address and actual source port. Echo `boot` and `seq`. Send `stage: 3` when ready or after applying the command, or `stage: 4` on failure. For duplicate commands repeat the reply without applying the command again. The host can retry after 100 and 200 ms. The `time` field is Unix time in seconds. Use `boot` and `seq` for ordering. This channel carries no driver or lap data.

```json
{"type":"chost.ack","v":1,"boot":123,"seq":1,"stage":3}
```

**New in 0.2.188** · [Four Wi-Fi destinations for lights and displays, with Race Monitor and Live Events examples in German](WLAN-UNICAST.md)

## Timing with C-Host 0.2.187

When automatic start is selected on the host, external race control still reports `configuration.race.mode = "race"`. Start preparation begins as soon as all drivers present are ready. One driver is enough. Vehicle confirmation is still required.

Read the current state before releasing the start. If `canReady=false`, do not send `ready`. To change only the lap count, omit `mode` from the configuration patch. Explicitly sending `mode: "race"` switches back to manual release. Only the local host can select `mode: "automatic"`.

## Timing with C-Host 0.2.186

[Test report in German](PRUEFSTAND.md) · [Browser module](chost-client.mjs) · [N-016 specification in German](N-016-BETREIBER-RENNLEITUNG.md)

The interface stays on **chost-timing v2**. The existing browser module and backend example remain compatible.

- **Race.** Keep grid order until the first scored lap. A crossing with `lap: 0` sets the timing reference. Neither that crossing nor a change in `trackPosition` counts as a lap.
- **Practice.** Rank by the fastest scored lap including that lap’s penalty. Grid order breaks ties. Practice results omit drivers without a scored lap.
- **Corrections.** On `lap-correction`, replace the measurement identified by `measurementId` and count the lap once. Use `results[].position` from the latest verified final result for the same session. `bestMs` is the fastest raw lap. Do not add the sum of all penalties to it.
- **Limits.** A scored lap can take 1 to 86,400,000 ms. The host stores up to 1,024 lap records per driver.

For example, a lap of 8,000 ms with a 500 ms penalty scores 8,500 ms. A clean lap of 8,300 ms wins. Sorting by `bestMs` alone can reverse the order.

## New in 0.2.171

### What Hybrid Club needs to change

C-Host 0.2.171 reports `busy` to external timing apps. To open the lobby
automatically when it becomes available, update [chost-client.mjs](chost-client.mjs)
and replace `await host.openLobby();` in the click handler with this line.

```js
await host.openLobbyWhenReady();
```

Use the existing client with `race.control`. The module opens the lobby
immediately if possible. After a confirmed `503 busy` it retries on the
same connection for up to 45 seconds by default. Disable the open button
while waiting. The optional `onBusy` callback can show a message.

**`stop.abort()` is optional.** Use it only for a “Stop waiting” button.
It prevents further attempts and leaves the connection, lobby and race
alone. A request already sent may still open the lobby. Check the lobby
status afterwards. [Optional example in German](README.md#optional-warten-abbrechen)

**After a race**, show “Waiting for drivers” only when the host confirms
the lobby is open. If a read fails after `closeLobby()`,
[Retry must resume the interrupted operation](#reopening-the-lobby-after-a-race).
Reconnecting with `timing.read` leaves the lobby closed.

### Sharing the live connection

**Use one live connection per C-Host for your timing application.**
Share one `ChostClient` across views. Call `connect()` once, share its
pending promise, and run `followEvents()` once. If several tabs are open,
let one tab own the connection. Send race control commands through the
same client. Do not start a second event stream or polling loop.
`followEvents()` handles reconnection. When leaving, abort the stream
and await its completion before starting another. `release()` only
releases control. `connectArchive()` replaces the client’s live session.

Keep the connection during `busy` and between runs. Disable opening while
`(await host.lobbyStatus()).busy` is true. Read `await host.state()` again before
enabling start or repeat. Check `lobbyOpen`, `canReady`, `hostReady` and
`canRestart`. Allow withdrawal of an existing start authorization.
Only `openLobbyWhenReady()` retries opening automatically. Do not
replay start or repeat on a later race. The host prioritizes signed
results and transfers runs to NanoTimer in the background.
[Browser module](chost-client.mjs) · [C5 test report](PRUEFSTAND.md)

The local `/kiosk` view shows speed, lap count, best lap and battery for museum stations. It needs no additional timing session.

ESP32-C5 with **chost-timing v2**. Live push requires firmware **0.2.95**. [USB installer](https://silentserver.eu/chost/)

From **0.2.110**, the optional **Manufacturer Tags** setting is off by default.
When enabled, the same generated driver/manufacturer identifier is used in the
existing timing address fields and by the Bluetooth timing loop. Check
`info.manufacturerTags`. [Fields and recovery](README.md#manufacturer-tags-ab-02110)

## Connect a timing application

1. Put the ESP32 and the Carrera phones on the same local network. On the ESP32 choose **Betriebsmodus → Externe Zeitnahme**. Choose the linked device for HTTPS or enter a local HTTP address such as `http://chost-beispiel.local`.
2. Install your provider's password-protected P12 file on the timing backend. Keep its password and private key on that backend. The backend checks the signed-in user, request integrity and their race-control role before requesting a grant. [Provider administration](https://silentserver.eu/chost/operators/)
3. Serve your browser application over HTTPS. Import [chost-client.mjs](chost-client.mjs) and provide a callback for your own backend grant endpoint. [PHP example](backend-example.php)
4. Confirm the device identity on the first connection. Ask the user for the host password if enabled. Allow local-network access when the browser asks.

The backend uses mutual TLS to request a grant, which is bound to the browser, ESP32, site origin and permissions. The 60-second grant opens an encrypted local channel. Measurement data and commands travel directly between the ESP32 and the timing browser. [Grant endpoint](https://silentserver.eu:47890/chost/api/v1/operators/grant)

On C-Host **0.2.168** and later, use the complete `timingUrl` from the linked
host list for live timing over HTTPS. The browser connects to the C-Host on
port 8443 in the same IPv6 subnet. Check `/timing/v2/info` for connectivity.
Use the local IPv4 HTTP address for the device web interface and the run
archive. [Direct HTTPS connection](README.md#direkter-https-zugriff-über-ipv6)

## Read and control

- **timing.read** reads the initial **snapshot()**, monotonic clock, driver and app versions, cars and received setup data, laps, penalties, sectors, last reported positions and start phases. Fields the Carrera app did not supply can be missing or null.
- **race.control** also allows **acquire()**, **configure()**, **ready()** and **finish()**. With an idle lobby, configure race format, shared or individual starts, laps or duration, start lights, track name and mode, minimum lap time, target count, module code, sector points, driving aids, tire and fuel options, penalties and boost. Each change uses the current revision. Ready and finish also require the current race session ID.
- From 0.2.92, certified controllers can create, join and leave online rooms with `createRoom()`, `joinRoom(invitation)` and `leaveRoom()`. Use `roomStatus()` until a direct encrypted connection is confirmed. Timing data comes from the host that created the room. [Room API](README.md#gemeinsam-fahren).
- From 0.2.93, `info.ipAddress` reports the current Wi-Fi IPv4 address. Certified controllers can change the ESP operating mode with `setOperatingMode(mode)`. Race formats remain in `configure({race: ...}, revision)`. [Operating mode](README.md#esp-betriebsmodus).
- Wi-Fi, host password, audio preferences, Discord and firmware maintenance are configured locally.

From **0.2.129**, callers with `race.control` can read and control the local
Carrera lobby on the room leader with `lobbyStatus()`, `openLobby()`, and
`closeLobby()`. Closing disconnects local drivers and finishes an active run.
From 0.2.149 it leaves the online room active. Use `leaveRoom()` for the room.
Manual race release uses `ready()`. [Lobby API](README.md#lokale-carrera-lobby-ab-02129)

Both `signal` and `onBusy` are optional for `openLobbyWhenReady()`.
The module calls `onBusy` once on the first confirmed `503 busy` and retries with
a fresh sequence after 250 ms, 500 ms and then once per second for up to
45 seconds. Concurrent calls share the first request. Closing the lobby,
releasing control or aborting stops further attempts. A different controller
or a `lobby_busy` conflict requires caller action. `openLobby()` still reports
a confirmed refusal as a `ChostError`. Only use `retryPending()` for an
unconfirmed reply. The new firmware also exposes `busy` in `lobbyStatus()`.

From **0.2.133**, an individual start is released for each driver once their
Carrera app has confirmed that its car is ready. `driver-started` marks that
release. Drivers still connecting their cars can start later.

From **0.2.130**, `vehicleCatalog(playerId)` lets a certified timing system
read the reported cars of a connected Carrera account. The C-Host keeps no
persistent vehicle catalog. `vehicleInstanceId` distinguishes individual
cars, including cars of the same model. [Vehicle catalog API](README.md#fahrzeugabfrage-nach-carrera-benutzer-id-ab-02130)

In Standalone, `info.roomControlAvailable` is false and the C-Host reports
`mode_inactive`. NanoTimer checks the online room through `roomStatus()`
in External Timing mode. [NanoTimer and Standalone](README.md#nanotimer-lobby-und-standalone)

For stored runs, use `connectArchive()`, `listArchive()` and `readArchive()`
with an authorized archive session. This works in Standalone, too. The C-Host
retrieves synchronized runs from the NanoTimer archive and needs internet
access for that request.
[Run archive API](README.md#gespeicherte-läufe-vom-c-host-lesen)

On free tracks, optional experimental distance validation can affect which
laps count from 0.2.148. [Track settings](README.md#konfigurationsfelder)

After restarting a lobby, wait for the live `race-state` event with
`data.state: "loading"` to identify the new run by `record.sessionId`.
Apply delayed results only to the matching run. The controller's `sessionId`
and configuration `revision` serve race control.
[Run identity and delayed results](README.md#laufzuordnung-nach-einem-lobby-neustart)

## Repeat the current session

With `session-restart-v1` and an acquired `race.control` lease, use the
displayed director state. When `state.canRestart` is true, call
`await host.restartSession(state.revision, state.sessionId)`. The host
keeps the result, archives the run as usual and leaves the lobby open
with the same settings. Drivers rejoin in the Carrera app. The reply
includes `endedSessionId` and `lobbyOpen`. If the host replies `503 busy`,
check the revision and session again before retrying. Never repeat the
command on a new race.

## Reopening the lobby after a race

**Show “Waiting for drivers” only after the host confirms the lobby is open.**
The C-Host remembers a closed lobby across reboots. A connection with
`timing.read` can receive timing data. Both `lobbyStatus()` and opening
the lobby also require `race.control`.

With `session-restart-v1` and `canRestart=true`, use
[`restartSession()`](#repeat-the-current-session). If the reply confirms
`lobbyOpen=true`, drivers can rejoin. If `canRestart=false`, read the state
again. Avoid closing an open lobby as a fallback. `closeLobby()` disconnects
all drivers.

You closed the lobby for the next run. Then `snapshot()`
returned a confirmed `503 busy` before you called `openLobbyWhenReady()`.
The lobby stays closed even if timing data resumes. Show “Lobby closed – retry”.

### What the Retry button should do

1. **Resolve any unanswered request.** Keep the same client. If `host.pending`
   is set, call `await host.retryPending()` first. While the outcome is
   unknown, show “Lobby status unknown” and send no new command. An HTTP
   error or `busy` on the device web page cannot tell you whether the lobby
   command succeeded. A confirmed `503 busy` in the decrypted reply
   completes the request. Do not call `retryPending()` for it.
2. **Check the request still applies.** Read `await host.lobbyStatus()` and
   `await host.state()`. Compare the device, `bootId`, race control
   `sessionId` and `revision` with the expected values. If they changed,
   another controller is in charge or the intended run is unclear, show the
   current state and ask for a new decision. Leave a deliberately closed
   lobby closed.
3. **Resume at the failed step.** Repeat any required read such as
   `snapshot()`. If a required read fails again, show the error and stop.
   Check `canConfigure` before changing settings. Skip opening
   if the lobby is already open. If it is closed and the user still wants
   it open, call `await host.openLobbyWhenReady()`. Only this call retries
   opening automatically after a confirmed `503 busy`.
4. **Confirm the result.** Wait for `open=true` in the lobby response or
   `lobbyOpen=true` in the current race state before inviting drivers back.
   After cancellation or timeout, resolve any pending reply and check again.
   If the lobby is still closed, offer “Retry”.

**Manual start authorization is a separate action.** While holding race
control, read `const state = await host.state()` immediately beforehand.
Send `await host.ready(true, state.revision, state.sessionId)` only for the
selected run when `state.lobbyOpen && state.canReady && !state.hostReady`.
If `canReady=false`, keep authorization disabled even after a timeout.
Never replay an old start command.

## Yellow flag and restart lights

During a race, select **Yellow flag** or **Clear yellow flag** in the **Race Monitor**.
For an online room, use the Race Monitor of the host that created the room.

From firmware **0.2.133**, enable **Restart lights after a yellow flag** in
**Race settings** while the lobby is empty. By default, clearing the flag
ends the yellow phase immediately. With restart lights enabled, the Carrera
app shows the lights and the yellow phase ends at green. The race clock
keeps running.

External race control can set `race.yellowRestartLights` with `configure()`.
The `yellow-flag` event reports `active: true` and `restarting: true` while
the restart lights are active, then `active: false` at green.

From **0.2.139**, `setYellowFlag(true, revision, sessionId)` sets the flag.
Use `setYellowFlag(false, revision, sessionId, {restartLights: true})` to
clear it with restart lights, or pass `false` as `restartLights` to clear it
immediately. Omitting `restartLights` uses the saved race setting. This command
requires `race.control`, the race-control lease and a running race clock on
the host that created the room. [Command reference](README.md#gelbe-flagge-über-die-externe-zeitnahme-ab-02139)

## Example

    const liveView = new AbortController();
    await host.followEvents({
      signal: liveView.signal,
      onSnapshot: applySnapshot,
      onLapPreview: showPendingLap,
      onBatch: applyEvents,
      onGap: reportGap
    });

From firmware 0.2.95, the ESP32 sends measurements as they arrive over the encrypted local connection. The browser module reconnects with the last applied cursor and retrieves available durable data after a gap. Use an `AbortController` for `liveView` and abort it when closing the view. Existing clients can still call `events()`. Deduplicate durable records by ID and live records by boot ID and sequence. Replace positions only when a list is supplied. [Live stream protocol in German](README.md#verschlüsselter-live-kanal-ab-0295)

From 0.2.137, edit the club name, lobby name and virtual host account and car names in the ESP's local setup. `state()` returns the saved values. A `configure` request that proposes a different name returns `403 host_names_read_only`.

From 0.2.138, `configure({externalLobbyName: 'Club race'}, revision)` stores a lobby name for External Timing mode. An empty string selects the local name. Standalone mode uses the local lobby name. `state().activeLobbyName` shows the name in use.

From **0.2.101**, entries in `positions` and the `profile` returned by `clients` may include `pitLane: {kind, lane}`. The values of `kind` are 0 for none, 1 for approaching and 2 for in the pit lane. `lane` is the integer reported by the Carrera app. The field appears after the first report in the current connection.

From 0.2.97, `onLapPreview({id, record})` shows lap times before they reach flash. A null record clears the preview. Use the confirmed `onBatch` record with the same ID for scoring and storage.

From 0.2.96 the host signs final results and corrections with its device key. The stream verifies the proof automatically. For archived events use `host.verifyResult(record)` or the exported offline verifier with the confirmed public key. [Protocol](README.md#signierte-abschlussergebnisse-ab-0296).

Sector indices in configuration start at 1. Position and snapshot sector indices start at 0. A free track has no module code or module sector list. A target count above one groups target detections. Race lap times have millisecond precision. Position reports describe the last update received from the app.

On a real C5 we verified certificate authorization, permitted and denied controls, settings round trips, reading, and creating a room from the host page. Timing transport and data processing also passed automated tests. This test did not include a driven race across two physical hosts. [Protocol reference in German](README.md) · [Test report in German](PRUEFSTAND.md)

## Protected run downloads

The ESP downloads a signed, encrypted `.chost` file without asking for a recipient. A timing provider can open it with any currently valid operator PKCS#12, including a certificate issued after the download. Once the public export key has been cached, local runs can be downloaded even after an offline restart.

The operator backend calls `chost_unlock_protected_run` in `backend-example.php` with its PKCS#12. Use `openProtectedRun(bytes, { unlock, expectedDeviceKeyId })` from `chost-client.mjs` to verify and decrypt. For a known host, use the device key ID from its authenticated profile. Keep the certificate and the released key in the backend. Verified on a C5 with local firmware 0.2.123.
