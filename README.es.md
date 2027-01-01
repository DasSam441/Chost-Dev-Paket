# Guía de integración de C-Host – Español

## IPv6 tras la reconexión wifi en la versión 0.2.190 (secuencia 392)

Si IPv6 estaba activo, C-Host vuelve a solicitarlo al restablecer la interfaz wifi. IPv4 puede funcionar antes de que haya una dirección IPv6 global disponible. Si cambia la dirección, vuelve a consultar la lista de hosts y usa la `timingUrl` actual. La API sigue igual. [Pruebas en alemán](PRUEFSTAND.md)

## Audio y cabina del piloto en la versión 0.2.190

Los ajustes de audio y la cabina desplegable utilizan los datos de carrera disponibles en el navegador. La API de cronometraje externo sigue igual. [Resultados de las pruebas en alemán](PRUEFSTAND.md)

## Reconexión wifi en la versión 0.2.189

Si el host pierde la dirección IPv4 y sigue conectado a la red wifi, vuelve a solicitarla al cabo de ocho segundos. Tras un total de 20 segundos sin dirección, intenta volver a conectarse a la red wifi. La API de cronometraje sigue igual. [Resultados de las pruebas en alemán](PRUEFSTAND.md)

## Obtener la dirección HTTPS de un C-Host por cuenta

El certificado P12 identifica a tu sitio ante SilentServer. El usuario inicia
sesión en SilentServer mediante Discord, Google u otro método disponible con
la cuenta que tiene el dispositivo en **Meine Hosts**. Iniciar sesión en tu
sitio con Discord no basta. No se puede buscar un equipo por ID de Discord.

Tu servidor envía `start`, `exchange` y `list` por TLS mutuo a
`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host`
y conserva el token. El usuario elige un `hostId` de la lista actual.
Pasa su `timingUrl` completa a `ChostClient`. El [ejemplo para el navegador](timing-address.mjs)
vuelve a consultar la lista ante fallos temporales o si la dirección HTTPS
aún no está disponible. No la deduzcas de `url` ni cambies de equipo si
desaparece el seleccionado. [Inicio de sesión y ejemplos JSON en alemán](HOST-VERKNUEPFUNG.md)

## Ayudas a la conducción en desafíos · 0.2.188

Comprueba que `features` de `GET /timing/v2/info` incluya `own-driving-settings-control-v1`. Activa el cronometraje externo y usa `timing.read` y `race.control` en el anfitrión principal. Para un desafío sin asistencia de dirección ni de frenado, aplica estos ajustes **antes de que entren los pilotos**.

```js
if (!host.info.features?.includes('own-driving-settings-control-v1')) {
  throw Error('Se requiere C-Host 0.2.188 o posterior');
}
const before = await host.acquire();
if (!before.canConfigure) throw Error('Espera a que se vacíe la sala');
const state = await host.configure({
  driving: {allowOwnDrivingSettings: false, steeringAssist: 0, brakeAssist: 0}
}, before.revision);
const driving = state.configuration.driving;
if (driving.allowOwnDrivingSettings !== false ||
    driving.steeringAssist !== 0 || driving.brakeAssist !== 0) {
  throw Error('Comprueba las ayudas antes de dar la salida');
}
```

Consulta `configuration.driving.allowOwnDrivingSettings` en la respuesta de `director`. El valor de fábrica `false` impone los ajustes del anfitrión, incluidas las ayudas que tenga activadas. Usa `true` para permitir ajustes individuales. Solo se admiten booleanos JSON. Los campos omitidos conservan su valor. El ajuste se mantiene al reiniciar o ceder el control. Si hay pilotos, espera o pasa `{defer: true}` como tercer argumento. Una solicitud en cola aún no se ha aplicado. Vuelve a comprobar la revisión y los valores antes de dar la salida.

En el perfil de `clients`, `reportedSettings` contiene los datos originales o `null`. Comprueba `effectiveSettings` y `settingsAuthority`. Si se permite y se recibe una configuración individual válida, se indica `driver`. En los demás casos se aplican los valores del anfitrión (`host`). El archivo local de la carrera recoge las ayudas individuales de dirección y frenado en `effectiveDrivingAssists`. La firma `signed-results-v1` no cubre el permiso ni las ayudas.

Las versiones 0.2.169–0.2.187 omiten el campo cuando está desactivado. Solo el propietario puede cambiarlo en el anfitrión. Un cambio remoto devuelve `403 own_driving_settings_read_only`. Omite el campo en versiones anteriores. [Detalles en alemán](README.md#fahrhilfen-für-challenges-ab-02188) · [Pruebas](PRUEFSTAND.md)

## Semáforo wifi por unicast UDP · 0.2.187

[Protocolo completo en alemán](WLAN-STARTAMPEL.md) · [Receptor ESP32](ChostAmpel/ChostAmpel.ino)

Guarda una dirección IPv4 en **Cronometraje → WLAN-Startampel** (`/track-light`). El host envía un objeto JSON por datagrama al puerto UDP `5017` en la misma subred local de confianza. Los comandos son `prepare`, `red`, `yellow`, `green` y `off`. La prueba de colores empieza al confirmar la preparación.

```json
{"type":"chost.light","v":1,"boot":123,"seq":1,"color":"prepare","time":1800000000}
```

Responde desde el puerto `5017` a la IP y al puerto de origen del remitente. Copia `boot` y `seq`. Envía `stage: 3` cuando el receptor esté listo o haya aplicado el comando, o `stage: 4` si falla. Ante un duplicado, repite la respuesta sin ejecutar otra vez el comando. El host puede repetir el envío a los 100 y 200 ms. El campo `time` indica la hora Unix en segundos. Usa `boot` y `seq` para el orden. Este canal no incluye datos de pilotos ni de vueltas.

```json
{"type":"chost.ack","v":1,"boot":123,"seq":1,"stage":3}
```

**Novedad de 0.2.188** · [Cuatro destinos wifi para semáforos y pantallas con ejemplos de Race Monitor y Live Events en alemán](WLAN-UNICAST.md)

## Cronometraje con C-Host 0.2.187

Cuando se selecciona la salida automática en el host, la dirección de carrera externa sigue mostrando `configuration.race.mode = "race"`. La preparación de la salida empieza cuando todos los pilotos presentes están listos. Basta con un piloto. Sigue siendo necesario confirmar el coche.

Consulta el estado actual antes de autorizar la salida. Si `canReady=false`, no envíes `ready`. Para cambiar solo el número de vueltas, omite `mode` en la solicitud de configuración. Si envías `mode: "race"`, vuelves a la autorización manual. Solo puedes elegir `mode: "automatic"` en el host local.

## Cronometraje con C-Host 0.2.186

[Pruebas en alemán](PRUEFSTAND.md) · [Módulo del navegador](chost-client.mjs) · [Especificación N-016 en alemán](N-016-BETREIBER-RENNLEITUNG.md)

La interfaz sigue usando **chost-timing v2**. El módulo del navegador y el ejemplo de backend actuales siguen siendo compatibles.

- **Carrera.** Mantén el orden de salida hasta la primera vuelta válida. El paso con `lap: 0` fija la referencia de tiempo. Ni ese paso ni un cambio de `trackPosition` cuentan como vuelta.
- **Entrenamiento.** Decide la vuelta válida más rápida con la penalización de esa vuelta. En caso de empate cuenta la posición de salida. El resultado de entrenamiento excluye a quienes no tengan vueltas válidas.
- **Correcciones.** Al recibir `lap-correction`, sustituye la medición indicada por `measurementId` y cuenta la vuelta una sola vez. Usa `results[].position` del último resultado final verificado de la misma sesión. `bestMs` es el mejor tiempo sin penalizaciones. No le sumes todas las penalizaciones.
- **Límites.** Una vuelta válida puede durar de 1 a 86.400.000 ms. El host guarda hasta 1.024 registros de vuelta por piloto.

Por ejemplo, una vuelta de 8.000 ms con 500 ms de penalización cuenta como 8.500 ms. Gana una vuelta limpia de 8.300 ms. Ordenar solo por `bestMs` puede invertir la clasificación.

## Novedades de 0.2.171

### Qué debe cambiar Hybrid Club

C-Host 0.2.171 comunica `busy` al cronometraje externo. Para abrir la sala
en cuanto esté disponible, actualiza [chost-client.mjs](chost-client.mjs)
y sustituye `await host.openLobby();` en el botón de apertura por esta línea.

```js
await host.openLobbyWhenReady();
```

Usa el cliente ya conectado con `race.control`. El módulo abre la sala
de inmediato si es posible. Tras un `503 busy` confirmado, vuelve a
intentarlo por la misma conexión durante un máximo de 45 segundos
de forma predeterminada. Desactiva el botón durante la espera.
Si quieres mostrar un aviso, usa la función opcional `onBusy`.

**`stop.abort()` es opcional.** Úsalo solo si quieres ofrecer el botón
«Cancelar espera». Detiene los próximos intentos y mantiene la conexión,
la sala y la carrera. Una solicitud ya enviada aún puede abrir la sala.
Comprueba después el estado de la sala.
[Ejemplo opcional en alemán](README.md#optional-warten-abbrechen)

**Después de la carrera**, muestra «Esperando a los pilotos» solo cuando
el dispositivo confirme que la sala está abierta. Si falla una consulta
tras `closeLobby()`, [«Volver a intentar» debe reanudar la operación](#volver-a-abrir-la-sala-después-de-la-carrera).
Al reconectar con `timing.read`, la sala sigue cerrada.

### Una conexión compartida

**Usa una sola conexión en directo por C-Host en tu aplicación de cronometraje.**
Comparte un único `ChostClient` entre las vistas. Llama a `connect()` una
sola vez, comparte la promesa pendiente y ejecuta `followEvents()` una
sola vez. Si hay varias pestañas, solo una gestiona la conexión. Envía
las órdenes de carrera por el mismo cliente. No abras otro canal ni
inicies consultas de eventos en paralelo. `followEvents()` se reconecta
automáticamente. Al salir, cancela el canal y espera a que termine antes
de abrir otro. `release()` solo libera la dirección de carrera.
`connectArchive()` sustituye la sesión en directo del cliente.

Mantén la conexión entre intentos y durante `busy`. Bloquea la apertura
mientras `busy` sea verdadero en `await host.lobbyStatus()`. Antes de
habilitar la salida o la repetición, consulta `await host.state()` y
comprueba `lobbyOpen`, `canReady`, `hostReady` y `canRestart`. Permite
retirar una autorización ya concedida. Solo `openLobbyWhenReady()`
reintenta la apertura automáticamente. No repitas órdenes de salida ni
de reinicio en otra carrera. El C-Host da prioridad al resultado firmado
y envía las sesiones a NanoTimer en segundo plano.
[Módulo del navegador](chost-client.mjs) · [Pruebas con el C5](PRUEFSTAND.md)

La vista local `/kiosk` muestra velocidad, vueltas, mejor tiempo y batería de los puestos del museo. No requiere otra sesión de cronometraje.

ESP32-C5 con protocolo **chost-timing v2**. El canal en directo requiere el firmware **0.2.95**. [Instalador USB](https://silentserver.eu/chost/)

Desde **0.2.110** es posible activar **Manufacturer Tags** en el ESP32.
El cronometraje externo y por Bluetooth reciben el mismo identificador
generado por piloto y fabricante. Consulta `info.manufacturerTags`.
[Campos y recuperación](README.md#manufacturer-tags-ab-02110)

## Conectar el cronometraje

1. Conecta el ESP32 y los móviles con la aplicación Carrera a la misma red local. En el ESP32, elige **Betriebsmodus → Externe Zeitnahme**. Elige el equipo vinculado para usar HTTPS o introduce una dirección HTTP local como `http://chost-beispiel.local`.
2. Instala en el servidor de tu aplicación el archivo P12 de tu proveedor, protegido por contraseña. Guarda la contraseña y la clave privada en ese servidor. Antes de solicitar una autorización, comprueba la sesión del usuario, la validez de la solicitud y sus permisos de dirección de carrera. [Gestión de proveedores](https://silentserver.eu/chost/operators/)
3. Sirve la aplicación web por HTTPS. Importa [chost-client.mjs](chost-client.mjs) y configura la función que llama al servicio de autorización de tu propio servidor. [Ejemplo en PHP](backend-example.php)
4. Verifica la identidad del equipo en la primera conexión. Pide al usuario la contraseña del ESP32 si está activada. Permite el acceso a la red local cuando el navegador lo solicite.

El servidor de cronometraje usa TLS mutuo para solicitar una autorización vinculada al navegador, al ESP32, al origen del sitio y a los permisos. La autorización dura 60 segundos y permite establecer el canal local cifrado. Los datos y los comandos viajan directamente entre el ESP32 y el navegador. [Servicio de autorización](https://silentserver.eu:47890/chost/api/v1/operators/grant)

A partir de C-Host **0.2.168**, usa la URL completa `timingUrl` de la lista
de equipos vinculados para el cronometraje en directo por HTTPS. El navegador
se conecta al C-Host en el puerto 8443 dentro de la misma subred IPv6.
Comprueba `/timing/v2/info`. Usa la dirección IPv4 local con HTTP
para la interfaz del equipo y el archivo de carreras.
[Conexión directa por HTTPS](README.md#direkter-https-zugriff-über-ipv6)

## Datos y dirección de carrera

- **timing.read** permite leer **snapshot()**, el reloj monotónico, los datos de pilotos, las versiones de la aplicación, los coches, las configuraciones recibidas, las vueltas, las penalizaciones, los sectores, la última posición comunicada y las fases del semáforo. Los valores que no envía la aplicación pueden aparecer como ausentes o nulos.
- **race.control** permite además **acquire()**, **configure()**, **ready()** y **finish()**. Con la sala en reposo se pueden cambiar el formato, la salida conjunta o individual, el número de vueltas o la duración, el semáforo, el tipo y nombre de la pista, el tiempo mínimo de vuelta, el número de objetivos, los módulos, los sectores, las ayudas de conducción, los neumáticos, el combustible, las penalizaciones y el impulso. Usa la revisión actual al modificar los ajustes. Para la salida y el final también se exige el identificador de la sesión.
- Desde 0.2.92, una sesión certificada con permiso de control puede crear, unirse y salir de una sala con `createRoom()`, `joinRoom(invitation)` y `leaveRoom()`. Consulta `roomStatus()` hasta que se confirme la conexión cifrada directa. El cronometraje se conecta al host que creó la sala. [API de salas](README.md#gemeinsam-fahren).
- Desde 0.2.93, `info.ipAddress` indica la dirección IPv4 de la red wifi. Las sesiones certificadas con permiso de control pueden cambiar el modo del ESP con `setOperatingMode(mode)`. El formato de carrera se configura con `configure({race: ...}, revision)`. [Modo del ESP](README.md#esp-betriebsmodus).
- La red inalámbrica, la contraseña del equipo, el audio, Discord y el firmware se configuran localmente.

Desde **0.2.129**, una sesión con `race.control` puede consultar, abrir y cerrar
la sala local de Carrera del host principal con `lobbyStatus()`, `openLobby()`
y `closeLobby()`. El cierre desconecta a los pilotos locales y finaliza la
carrera activa. Desde 0.2.149 la sala en línea sigue activa. Para salir de
ella usa `leaveRoom()`. La salida manual se autoriza con `ready()`.
[API de la sala](README.md#lokale-carrera-lobby-ab-02129)

En `openLobbyWhenReady()`, `signal` y `onBusy` son opcionales.
El módulo llama a `onBusy` una vez al recibir el primer `503 busy` confirmado. Usa una
secuencia nueva tras 250 ms, luego 500 ms y después cada segundo durante
un máximo de 45 segundos. Las llamadas simultáneas comparten el primer
intento. Cerrar la sala, ceder el control o cancelar detiene los reintentos.
Los conflictos `director_busy` y `lobby_busy` requieren intervención.
`openLobby()` comunica el rechazo confirmado con `ChostError`. Utiliza
`retryPending()` solo para una respuesta sin confirmar. El nuevo firmware
también incluye `busy` en `lobbyStatus()`.

Desde **0.2.133**, cada piloto puede tomar la salida individual en cuanto su
aplicación Carrera confirma que el coche está listo. El evento `driver-started`
marca esa salida. Los pilotos que aún están conectando su coche pueden salir más tarde.

Desde **0.2.130**, `vehicleCatalog(playerId)` permite al cronometraje certificado
consultar los coches comunicados por una cuenta Carrera conectada. El C-Host
no guarda el catálogo de forma permanente. `vehicleInstanceId` distingue
coches aunque sean del mismo modelo.
[API de vehículos](README.md#fahrzeugabfrage-nach-carrera-benutzer-id-ab-02130)

En modo autónomo, `info.roomControlAvailable` es falso y el C-Host indica
`mode_inactive`. NanoTimer consulta el estado de la sala en línea con
`roomStatus()` en el modo de cronometraje externo.
[NanoTimer y modo autónomo](README.md#nanotimer-lobby-und-standalone)

Para consultar carreras guardadas, usa `connectArchive()`, `listArchive()` y
`readArchive()` con una sesión autorizada de archivo. También funciona en
modo autónomo. El C-Host necesita internet para recuperar las carreras
sincronizadas del archivo NanoTimer. [API de archivo](README.md#gespeicherte-läufe-vom-c-host-lesen)

Desde 0.2.148, la validación experimental de distancia en pistas libres puede
afectar a qué vueltas cuentan. [Ajustes de pista](README.md#konfigurationsfelder)

Al reiniciar la sala, espera el evento en directo `race-state` con
`data.state: "loading"` para conocer el `record.sessionId` de la nueva carrera.
Aplica cada resultado tardío solo a la carrera correspondiente. El
`sessionId` de dirección de carrera y `revision` se usan para los comandos.
[Identificadores y resultados tardíos](README.md#laufzuordnung-nach-einem-lobby-neustart)

## Repetir la sesión actual

Con `session-restart-v1` y la dirección de carrera reservada mediante
`race.control`, usa el estado mostrado. Si `state.canRestart` es verdadero,
llama a `await host.restartSession(state.revision, state.sessionId)`.
El dispositivo conserva el resultado, archiva la sesión como de costumbre
y mantiene abierta la sala con los mismos ajustes. Los pilotos vuelven a
entrar desde la aplicación Carrera. La respuesta incluye `endedSessionId`
y `lobbyOpen`. Si recibes `503 busy`, revisa la sesión y la configuración
antes de reintentar. Nunca repitas la orden en otra carrera.

## Volver a abrir la sala después de la carrera

**Muestra «Esperando a los pilotos» solo cuando el C-Host confirme que la
sala está abierta.** Una sala cerrada sigue cerrada incluso después de
reiniciar el dispositivo. Con `timing.read` recibes datos de cronometraje.
Para consultar `lobbyStatus()` y abrir la sala también necesitas `race.control`.

Con `session-restart-v1` y `canRestart=true`, usa
[`restartSession()`](#repetir-la-sesión-actual). Si la respuesta confirma
`lobbyOpen=true`, los pilotos pueden volver a entrar. Si `canRestart=false`,
vuelve a consultar el estado. Evita cerrar la sala por precaución.
`closeLobby()` desconecta a todos los pilotos.

Supongamos que has cerrado la sala para la siguiente carrera y `snapshot()`
devuelve un `503 busy` confirmado antes de llamar a `openLobbyWhenReady()`.
Aunque vuelvas a recibir datos, la sala sigue cerrada. Muestra «Sala cerrada –
volver a intentar».

### Qué debe hacer el botón «Volver a intentar»

1. **Resuelve la solicitud pendiente.** Mantén el mismo cliente. Si hay una
   solicitud en `host.pending`, ejecuta primero `await host.retryPending()`.
   Mientras falte la respuesta, muestra «Estado de la sala desconocido» y
   no envíes otra orden. Un error HTTP o un aviso `busy` en la página del
   dispositivo no indica si la orden se ejecutó. Un `503 busy` confirmado
   en la respuesta descifrada ya resuelve la solicitud. En ese caso,
   no llames a `retryPending()`.
2. **Comprueba que la orden sigue vigente.** Consulta `await host.lobbyStatus()`
   y `await host.state()`. Compara el dispositivo, `bootId`, el `sessionId`
   de dirección de carrera y `revision` con los valores esperados. Si algo
   cambió, otro controlador dirige la carrera o hay dudas sobre la sesión,
   muestra el estado actual y pide una nueva decisión. Respeta un cierre
   intencionado.
3. **Retoma el paso que falló.** Repite las consultas necesarias, como
   `snapshot()`. Si una consulta necesaria vuelve a fallar, muestra el error
   y detén la operación. Comprueba `canConfigure` antes de cambiar los ajustes.
   Si la sala ya está abierta, omite la apertura. Si sigue cerrada y el
   usuario aún quiere abrirla, llama a `await host.openLobbyWhenReady()`.
   Solo esta llamada reintenta automáticamente la apertura tras un
   `503 busy` confirmado.
4. **Confirma la apertura.** Antes de invitar a los pilotos, espera a recibir
   `open=true` en la respuesta de la sala o `lobbyOpen=true` en el estado
   actual de la carrera. Si se cancela la espera o se agota el tiempo,
   resuelve cualquier solicitud pendiente y vuelve a consultar el estado.
   Si la sala sigue cerrada, ofrece «Volver a intentar».

**La autorización de la salida manual es una acción independiente.** Con la
dirección de carrera reservada, lee `const state = await host.state()` justo
antes de autorizar la salida. Envía
`await host.ready(true, state.revision, state.sessionId)` solo para la carrera
elegida y si se cumple `state.lobbyOpen && state.canReady && !state.hostReady`.
Si `canReady=false`, mantén la autorización desactivada aunque haya vencido
el plazo. Nunca repitas una orden de salida anterior.

## Bandera amarilla y semáforo de relanzamiento

Durante la carrera, selecciona **Bandera amarilla** o **Retirar la bandera
amarilla** en el **Monitor de carrera**. En una sala en línea, usa el monitor
del host que creó la sala.

Desde el firmware **0.2.133**, puedes activar **Semáforo de relanzamiento tras
bandera amarilla** en **Ajustes de carrera** con la sala vacía. Por defecto, la
fase amarilla termina en cuanto retiras la bandera. Con el semáforo activado,
la aplicación Carrera lo muestra y la fase amarilla termina con la luz verde.
El reloj de carrera sigue en marcha.

La dirección de carrera externa puede configurar `race.yellowRestartLights`
con `configure()`. El evento `yellow-flag` indica `active: true` y
`restarting: true` durante el relanzamiento y `active: false` con la luz verde.

Desde **0.2.139**, `setYellowFlag(true, revision, sessionId)` activa la bandera.
Usa `setYellowFlag(false, revision, sessionId, {restartLights: true})` para
retirarla con semáforo o pasa `false` en `restartLights` para retirarla de
inmediato. Si omites `restartLights`, se aplica el ajuste guardado. El comando
requiere `race.control`, la reserva de la dirección de carrera y el reloj de
carrera en marcha en el host que creó la sala. [Referencia](README.md#gelbe-flagge-über-die-externe-zeitnahme-ab-02139)

## Ejemplo de lectura

    const liveView = new AbortController();
    await host.followEvents({
      signal: liveView.signal,
      onSnapshot: applySnapshot,
      onLapPreview: showPendingLap,
      onBatch: applyEvents,
      onGap: reportGap
    });

Desde el firmware 0.2.95, el ESP32 envía las mediciones por el canal local cifrado según llegan. El módulo se vuelve a conectar con el último cursor aplicado y recupera los datos guardados que estén disponibles. Usa un `AbortController` para `liveView` y cancélalo al cerrar la vista. Los clientes existentes pueden seguir usando `events()`. Elimina duplicados por ID de registro duradero o por ID de arranque y secuencia. Sustituye las posiciones solo si recibes una lista. [Protocolo en alemán](README.md#verschlüsselter-live-kanal-ab-0295)

Desde 0.2.137, los nombres del club, de la sala, de la cuenta y del coche del host virtual se editan en la configuración local del ESP. `state()` devuelve los valores guardados. Si `configure` propone un nombre distinto, devuelve `403 host_names_read_only`.

Desde 0.2.138, `configure({externalLobbyName: 'Carrera del club'}, revision)` guarda un nombre para la sala en el modo de cronometraje externo. Una cadena vacía selecciona el nombre local. El modo autónomo usa el nombre local. `state().activeLobbyName` indica el nombre activo.

Desde **0.2.101**, las entradas de `positions` y el `profile` que devuelve `clients` pueden incluir `pitLane: {kind, lane}`. Los valores de `kind` son 0 para sin ocupación, 1 para aproximación y 2 para dentro de boxes. `lane` es el valor entero comunicado por la aplicación Carrera. El campo aparece después del primer aviso en la conexión actual.

Desde 0.2.97, `onLapPreview({id, record})` muestra la vuelta antes de guardarla en la memoria flash. Un registro nulo borra el avance. Usa el registro confirmado de `onBatch` con el mismo ID para la clasificación y el archivo.

Desde 0.2.96 el ESP32 firma los resultados finales y sus correcciones con su clave de dispositivo. El canal verifica la firma automáticamente. Para resultados archivados, usa `host.verifyResult(record)` o el verificador sin conexión con la clave pública confirmada. [Protocol](README.md#signierte-abschlussergebnisse-ab-0296).

En los ajustes, los índices de los sectores empiezan en 1. En las posiciones y en **snapshot**, empiezan en 0. La pista libre carece de código de módulos y de puntos de sector por módulo. Con varios objetivos se agrupan detecciones. Los tiempos de vuelta se expresan con precisión de milisegundos. La posición corresponde al último mensaje recibido de la aplicación.

En un ESP32-C5 se verificaron la autorización con certificado, los permisos, los cambios de configuración, la lectura y la creación de una sala desde el equipo. Los datos de cronometraje se comprobaron también de forma automatizada. La prueba no incluyó una carrera real con dos ESP32. [Referencia del protocolo en alemán](README.md) · [Informe de pruebas en alemán](PRUEFSTAND.md)

## Descargas de sesiones protegidas

El ESP descarga un archivo `.chost` firmado y cifrado sin pedir un destinatario. Cualquier certificado de operador PKCS#12 vigente puede abrirlo, incluso si se emitió después de la descarga. Cuando el ESP ya ha guardado la clave pública de exportación, los archivos locales también se pueden descargar tras un reinicio sin Internet.

El servidor del operador utiliza `chost_unlock_protected_run` de `backend-example.php` con su PKCS#12 y `openProtectedRun(bytes, { unlock, expectedDeviceKeyId })` de `chost-client.mjs` para verificar y descifrar. Para un host conocido, utiliza el identificador de clave de su perfil autenticado. Guarda el certificado y la clave de descifrado en el servidor. Probado en un C5 con firmware local 0.2.123.
