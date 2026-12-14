# C-Host mit einer externen Zeitnahme verknüpfen

Ein Nutzer kann einen C-Host aus seinem SilentServer-Konto für eine zertifizierte Zeitnahme freigeben. Die Zeitnahme speichert die stabile `hostId` für die Zuordnung im eigenen Benutzerkonto und fragt die aktuelle Adresse bei Bedarf erneut ab.

## Einmalcode im Portal

1. Der Nutzer meldet sich bei [Meine Hosts](https://silentserver.eu/chost/hosts/) an. Der C-Host muss dort bereits zugeordnet sein und sich mindestens einmal gemeldet haben.
2. Beim gewünschten Gerät wählt der Nutzer **Zeitnahme verbinden**, wählt den Namen der Zeitnahme und erstellt einen Einmalcode.
3. Der Nutzer gibt den Code in der Zeitnahme ein. Die Zeitnahme ordnet das Ergebnis dem gerade angemeldeten Nutzer ihrer eigenen Anwendung zu. Der Code gilt zehn Minuten und ist nur einmal einlösbar.

## Zugriff im Backend

`POST https://silentserver.eu:47890/chost/api/v1/operators/timing-host` erwartet JSON mit `Content-Type: application/json`. Jede Anfrage verwendet gegenseitiges TLS (mTLS) mit dem gültigen C-Host-Betreiberzertifikat des Anbieters. Das Backend prüft das Serverzertifikat für `silentserver.eu` und hält Betreiberzertifikat, privaten Schlüssel und Zugriffstoken serverseitig. Der Dienst unterstützt kein Browser-CORS.

Zum Einlösen sendet das Backend diesen JSON-Body. Im Feld `code` stehen die 32 kleingeschriebenen Hexzeichen aus dem Portal.

```json
{"schema":1,"action":"redeem","code":"0123456789abcdef0123456789abcdef"}
```

Bei Erfolg liefert die API HTTP 200 und ein Zugriffstoken mit 64 kleingeschriebenen Hexzeichen. Das Token wird bei der Einlösung einmal ausgegeben. Speichert es geschützt zusammen mit der `hostId` und der Zuordnung in eurer Anwendung.

```json
{
  "schema": 1,
  "accessToken": "<64 kleingeschriebene Hexzeichen>",
  "host": {
    "hostId": "0123456789abcdef0123456789abcdef",
    "name": "C-Host Vereinsbahn",
    "lastSeen": 1797249600,
    "url": "http://192.168.10.5/",
    "timingUrl": null,
    "timingStatus": "pending"
  }
}
```

Dieselbe Route gibt mit `action: "get"` die aktuellen Hostdaten aus. Die Antwort enthält `schema` und `host`. Das Token gehört in den JSON-Body.

```json
{"schema":1,"action":"get","accessToken":"<64 kleingeschriebene Hexzeichen>"}
```

Ein Beispiel für einen Aufruf mit einem PKCS#12-fähigen curl. Das Passwort kann curl abfragen. `request.json` enthält den jeweiligen Body und gehört in einen geschützten Arbeitsordner.

```sh
curl --silent --show-error --fail-with-body --cert-type P12 --cert "$CHOST_P12" \
  --header 'Content-Type: application/json' --data-binary @request.json \
  https://silentserver.eu:47890/chost/api/v1/operators/timing-host
```

| Feld | Bedeutung |
|---|---|
| `hostId` | Stabile Kennung der aktuellen Portal-Zuordnung. Adresswechsel ändern diese Kennung nicht. |
| `name` | Anzeigename des C-Hosts. |
| `lastSeen` | Letzter bestätigter Geräte-Check-in als Unix-Zeit in Sekunden. |
| `url` | Lokale IPv4-Adresse als HTTP-Link oder `null`. Der Link ist für Zugriffe im LAN vorgesehen. |
| `timingUrl` | Bestätigte HTTPS-Adresse des C-Hosts auf Port 8443 oder `null`. Für diese Adresse benötigt der Client IPv6-Konnektivität. |
| `timingStatus` | `ready` bei bestätigtem HTTPS, `pending` solange die HTTPS-Bestätigung aussteht, sonst `unavailable`. |

Der Abruf dient der Zuordnung und Adressermittlung. Für die Verbindung zum Host und die Rennrechte gilt der vorhandene [Timing-v2-Ablauf](README.md). Abrufbare Adressen können sich zwischen Geräte-Check-ins ändern. `lastSeen` zeigt den letzten Check-in und ist kein Live-Status.

## Fehler und Widerruf

| Ergebnis | Bedeutung |
|---|---|
| TLS-Fehler | Kein akzeptiertes Betreiberzertifikat oder fehlgeschlagene Serverprüfung. |
| HTTP 400 / 415 | Anfrageformat, Eingabefelder oder Content-Type korrigieren. |
| HTTP 403 | Betreiber oder Zertifikat gesperrt. |
| HTTP 404 `timing_host_not_found` | Code oder Token unbekannt, abgelaufen, verbraucht, widerrufen oder einem anderen Anbieter zugeordnet. |
| HTTP 429 / 503 | Anfrage begrenzen beziehungsweise bei vorübergehender Störung mit Abstand erneut versuchen. Bei unklarer Einlösung einen neuen Einmalcode anfordern. |

Der Nutzer kann unter **Meine Hosts → Zeitnahme verbinden → Freigaben** widerrufen. Auch das Entfernen des C-Hosts aus dem Portal sperrt den Zugriff. Ein neuer eingelöster Code für dieselbe Kombination aus Anbieter und Host ersetzt das bisherige Zugriffstoken. Ein erneuertes, gültiges Zertifikat desselben Anbieters kann die bestehende Zuordnung weiterverwenden.
