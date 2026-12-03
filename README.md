# Heizungssteuerung mit Arduino Uno zum Schutz des Aussen-Wasserhahns


## Überblick

Ein Arduino Uno misst mit zwei DS18B20 die Innen- und die Außentemperatur, zeigt beide Werte auf einem 20x4-I2C-Display an und schaltet über ein Relais eine [Heizung](https://github.com/elektro-slobbo/ArduinoSchuetztAussenWasserhahn/blob/master/README.md#heizung) ein, 
sobald die Außentemperatur unter die eingestellte Schwelle fällt. 
Die Innentemperatur bezeichnet die Temperatur am Wasserhahn. Dieser wird mit einer Heizung warm gehalten und ist zusätzlich mit Stoff (Handtuch, etc.) umwickelt. 

## Funktionen

- Messung von Innen- (Sin) und Außentemperatur (Sout) mit 12 Bit Auflösung, Messintervall 1 s
- Anzeige auf dem 4x20-Display mit einer Nachkommastelle
- Tendenzpfeil (steigend / fallend) hinter jedem Wert; er verschwindet, wenn der Wert 4 Minuten konstant bleibt
- Relais an A0: Heizung an, wenn die Außentemperatur unter der Schwelle (2,0 °C) liegt
- Statusanzeige des Ausgangs (AN / AUS) im Display
- Displaybeleuchtung geht nach 4 Minuten aus und wird per Touch-Modul / Taster an A3 wieder eingeschaltet
- Laufanzeige (Spinner) in der ersten Zeile zeigt, dass der Sketch läuft
- Beim Start: Anzahl der Sensoren und Adressen (die ersten 2 Bytes) im Display, vollständige Adressen im Seriellen Monitor (9600 Baud)

## Hardware

| Bauteil | Anzahl | Hinweis |
|---|---|---|
| Arduino Uno | 1 | |
| DS18B20 (TO-92) | 2 | beide parallel am 1-Wire-Bus |
| Widerstand 4,7 kΩ | 1 | Pull-up zwischen Daten (D13) und Versorgung (D12) |
| LCD 20x4 mit I2C-Modul | 1 | Adresse 0x27 (alternativ 0x3F) |
| Relaismodul | 1 | der Sketch erwartet aktiv-HIGH (HIGH = Relais zieht an) |
| Touch-Modul (z. B. TTP223) oder Taster | 1 | der Sketch wertet HIGH als "berührt" |
| Heizung mit eigener Spannungsquelle | 1 | über die Relaiskontakte COM und NO geschaltet |

## Pinbelegung

| Arduino-Pin | Verbunden mit | Funktion |
|---|---|---|
| D13 | DS18B20 DQ (beide) | 1-Wire-Datenleitung |
| D12 | DS18B20 VDD (beide) | Versorgung der Sensoren (HIGH) |
| GND | DS18B20 GND (beide) | Masse |
| A0 | Relais IN | Schaltausgang |
| A3 | Touch-Modul OUT | Displaylicht (INPUT_PULLUP) |
| A4 | Display SDA | I2C |
| A5 | Display SCL | I2C |
| 5V | Display VCC, Relais VCC, Touch VCC | Versorgung der Module |
| GND | Display GND, Relais GND, Touch GND | Masse |

Relaiskontakt: Heizung

## Display-Layout (20 Zeichen, 4 Zeilen)

```
Temperatur in °C  |
Sin : 21.5  ↑
Sout: 1.5  ↓
Schwelle: 2.0°C  AN
```

- Zeile 1: Titel, Spinner in Spalte 19
- Zeile 2: Innentemperatur mit Tendenzpfeil
- Zeile 3: Außentemperatur mit Tendenzpfeil
- Zeile 4: Schwelle und Status des Ausgangs (AN / AUS) in Spalte 18 bis 20

Werte werden nur neu geschrieben, wenn sie sich um mehr als 0,1 °C geändert haben.

## Parameter im Sketch

| Konstante | Wert | Bedeutung |
|---|---|---|
| `SCHWELLE` | 2.0 | Außentemperatur in °C, darunter Heizung an |
| `INTERVALL` | 1000 | Messintervall in ms |
| `displayLightTime` | 240 | Beleuchtungsdauer in Sekunden (4 min), gilt auch für das Ausblenden der Pfeile |
| `indexSensorInnen` | 0 | Index des Innensensors am Bus |
| `indexSensorAussen` | 1 | Index des Außensensors am Bus |
| Auflösung | 12 Bit | 0,0625 °C, Wandlung ca. 750 ms |

## Bibliotheken

- `Wire` (Arduino-Standard)
- `LiquidCrystal I2C` (Frank de Brabander)
- `OneWire` (Paul Stoffregen)
- `DallasTemperature` (Miles Burton)

## Hinweise und bekannte Punkte

1. **Zuordnung innen / außen:** Sie hängt vom Index am Bus ab, nicht von der Verdrahtung. Ist die Anzeige vertauscht, tauscht man die beiden Indizes oder spricht die Sensoren fest über ihre Adresse an.
2. **Relaissteuerung hängt am Innensensor:** Die Auswertung des Außensensors und das Schalten des Relais stehen im Zweig, der nur bei funktionierendem Innensensor läuft. Fällt Sin aus, bleibt das Relais im letzten Zustand.
3. **Fehler am Außensensor:** Die Außentemperatur wird nicht auf `DEVICE_DISCONNECTED_C` (-127 °C) geprüft. Bei einem Kabelbruch schaltet das Relais deshalb die Heizung ein. Fehlt der zweite Sensor beim Start ganz, bleibt das Relais aus.
4. **Keine Hysterese:** Bei Werten um 2,0 °C kann das Relais flattern. Sinnvoll wäre z. B. an unter 2,0 °C und aus über 3,0 °C.
5. **Touch / Taster:** Der Sketch wertet HIGH als Berührung. Bei einem einfachen Taster nach GND ist die Logik invertiert und die Beleuchtung bliebe immer an. Dann die Abfrage auf `== LOW` ändern.
6. **Relaismodul:** Viele Module sind aktiv-LOW. Dann arbeitet die Schaltlogik invertiert.
7. **Pull-up bei langem Kabel:** Zum Außensensor hilft bei längeren Leitungen ein kleinerer Pull-up (ca. 2,2 bis 3,3 kΩ) und abgeschirmtes Kabel.
8. **Versorgung der Sensoren über D12:** Beide DS18B20 ziehen zusammen nur wenige mA, das ist für einen Digitalpin unproblematisch. Display, Relais und Touch-Modul hängen an 5V.

## Heizung

Als Heizung kann natürlich alles möglich dienen. 
In meinem Fall habe ich ca. 5m Netzwerkkabel genommen und alles um den Aussen-Wasserhahn gewickelt.
Die einzelnen Adern des Netzwerkkabels habe ich vorher in Reihe geschaltet. Das ergibt zusammen ca. 6 Ohm. 
Ich habe daher noch ein 18 Ohm Widerstand dazu in Reihe geschaltet (Leistung beachten!).
Das Relais schaltet die Vin-Spannung des Arduino-Uno, das sind bei mir 9V. 
Es fließen also ca. 0,4A, das reicht aus um die Temperatur am Wasserhahn im Winter auf über 2°C zu halten.
