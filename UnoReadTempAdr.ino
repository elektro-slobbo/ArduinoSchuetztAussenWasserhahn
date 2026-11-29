#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Pinbelegung
const uint8_t PIN_DATA = 13;    // DS18B20 Datenleitung
const uint8_t PIN_VCC  = 12;    // DS18B20 Versorgung (5V)
const uint8_t PIN_AUSGANG = A0; // Schaltausgang
const uint8_t PIN_BUTTON = A3;  // Button/Taster/Touch

const int indexSensorInnen = 0; 
const int indexSensorAussen = 1;

int displayLightTime  = 240;    // 4min
int displayLightCount = displayLightTime;

int tempConstCounterIn = 0;         // zählt wie lange die temperatur schon konstant
int tempConstCounterOut = 0;

const float SCHWELLE = 2.0;         // Schwelle Aussentemp in °C, Heizung an 
//const float SCHWELLE_MAX = 15.0;  // Schwelle Innentemp in °C, Heizung aus
//const float SCHWELLE_MIN = 3.0;   // Schwelle Innentemp in °C, Heizung an
bool ausgang  = false;              // Status Relais
bool light = true;                  // Status Displaylicht

float tempSoutOld = 0.0;
float tempSinOld = 0.0;

// Pfeil oben
byte arrowUp[8] = {0b00100, 0b01110, 0b10101, 0b00100, 0b00100, 0b00100, 0b00100,0b00000};

// Pfeil unten
byte arrowDown[8] = {0b00000, 0b00100, 0b00100, 0b00100, 0b10101, 0b01110, 0b00100, 0b00000};

// Eigenes Zeichen für den Backslash '\' (5x8 Pixel)
byte mybackslash[] = {0b00000, 0b10000, 0b01000, 0b00100,0b00010,0b00001,0b00000,0b00000};

// Animations-Schritte: Backslash (Slot 0), '|', '/', '-'
char spinner[] = {0, '|', '/', '-'};
int indexSpinner = 0;

// Display: I2C-Adresse 0x27 (alternativ 0x3F), 20 Zeichen, 4 Zeilen
LiquidCrystal_I2C lcd(0x27, 20, 4);

OneWire oneWire(PIN_DATA);
DallasTemperature sensors(&oneWire);

DeviceAddress sensorAdresse;           // 8 Byte Adresse des Sensors
bool adresseGefunden = false;
uint8_t deviceCount = 0;

const unsigned long INTERVALL = 1000;  // Messintervall in ms
unsigned long letzteMessung = 0;


void zeigeAdresse() 
{
  deviceCount = sensors.getDeviceCount();
  DeviceAddress dAdr;
  lcd.setCursor(16, 3);
  lcd.print(deviceCount);
  lcd.setCursor(10, 3);
  if (adresseGefunden) 
  {
    lcd.setCursor(0, 3);
    Serial.print("HEX: ");
    for (uint8_t j = 0; j < deviceCount; j++) 
    {
      sensors.getAddress(dAdr, j);

      // lcd print
      for (uint8_t i = 0; i < 2; i++) // nur ersten 2 hex zahlen schreiben
      {        
        if (dAdr[i] < 16) 
           lcd.print('0');  // führende Null
        lcd.print(dAdr[i], HEX);
      }
      lcd.print(", ");

      // serial print 
      for (uint8_t k = 0; k < 8; k++) //
      {
        if (dAdr[k] < 16) 
           Serial.print('0');  // führende Null
        Serial.print(dAdr[k], HEX);
      }
      Serial.print(", ");
    }
    Serial.println();

    delay(3000);
    lcd.setCursor(0, 3);
    lcd.print("Schwelle: ");
    lcd.print(SCHWELLE,1);
    lcd.write(223);       // Gradzeichen (Standard-HD44780-Zeichensatz)
    lcd.print("C   ");       // Leerzeichen überschreiben alte Zeichen
  }
}


void checkAndSetOutput(const float temp)
{
  if (temp < SCHWELLE) 
  {
    digitalWrite(PIN_AUSGANG, HIGH);
    ausgang = true;
  } 
  else
  {
    digitalWrite(PIN_AUSGANG, LOW);
    ausgang = false;
  }
}


void trimPosition(const float temp)
{
    if(temp>=0) 
      lcd.print(" ");       // minus-zeichen ausgleichen
    if((temp<10) && (temp>-10))
      lcd.print(" ");       // einstellig ausgleichen
}


void setup() 
{
  // Relais-Ausgang zuerst festlegen:
  pinMode(PIN_AUSGANG, OUTPUT);
  digitalWrite(PIN_AUSGANG, LOW);

  // Taster Pin (Displaylicht einschalten)
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // Sensor über Pin 12 mit Spannung versorgen
  pinMode(PIN_VCC, OUTPUT);
  digitalWrite(PIN_VCC, HIGH);
  delay(100);  // Sensor kurz hochfahren lassen

  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.createChar(0, mybackslash); // Slot 0 = Backslash
  lcd.createChar(1, arrowUp);     // Slot 1 = Pfeil nach oben
  lcd.createChar(2, arrowDown);   // Slot 2 = Pfeil nach unten
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temperatur in ");
  lcd.write(223);                 // Gradzeichen (Standard-HD44780-Zeichensatz)
  lcd.print("C");                 // Leerzeichen überschreiben alte Zeichen

  sensors.begin();
  sensors.setResolution(12);      // 12 Bit = 0,0625 °C, Wandlung ca. 750 ms

  delay(500);                     // kurz mal inne halten bis alles ready

  adresseGefunden = sensors.getAddress(sensorAdresse, 0);
  zeigeAdresse();
}


void loop() 
{
  // Taster Displaylicht abfragen
  if (digitalRead(PIN_BUTTON) == HIGH)
  {
    displayLightCount = displayLightTime;
  }

  // Intervall-Zeit prüfen
  if (millis() - letzteMessung >= INTERVALL) 
  {
    letzteMessung = millis();

    // Displaylicht prüfen, schalten
    if(displayLightCount > 0)
    {
        displayLightCount--;
        if(!light) 
        {
            lcd.backlight();
          light = true;
        }
    }
    else
    {
        if(light) 
        {
          lcd.noBacklight();
          light = false;
        }
    }

    // spinner update
    lcd.setCursor(18, 0);
    lcd.write(spinner[indexSpinner]);       // Aktuelles Zeichen schreiben
    indexSpinner = (indexSpinner + 1) % 4;  // Zum nächsten Zeichen wechseln

    // Falls der Sensor beim Start fehlte: erneut suchen
    if (!adresseGefunden) 
    {
      sensors.begin();
      adresseGefunden = sensors.getAddress(sensorAdresse, indexSensorInnen);
      if (adresseGefunden) sensors.setResolution(12);
      zeigeAdresse();
    }

    // sensoren auslesen, Display update, Ausgang update...:
    sensors.requestTemperatures();
    float temp = sensors.getTempCByIndex(indexSensorInnen);

    lcd.setCursor(0, 1);
    if (temp == DEVICE_DISCONNECTED_C) 
    {
      lcd.print("Sensor Fehler!      ");
    } 
    else 
    {
      // innen sensor behandeln
      if( abs(temp-tempSinOld)> 0.1 )     // update alten wert, wenn wert geändert
      {
        lcd.print("Sin :");
        trimPosition(temp);
        lcd.print(temp, 1);               // eine Nachkommastelle

        // tendenz 
        lcd.print("  ");
        if(temp > tempSinOld)
          lcd.write(byte(1));             // Pfeil nach oben
        else
          lcd.write(byte(2));             // Pfeil nach unten

        tempSinOld = temp;                // merke neuen wert
        tempConstCounterIn = 0;           // reset konstant-zähler
      }
      else  // zählen wie lange wert schon konstant ist
      {
        if(tempConstCounterIn >= displayLightTime)
        {
            if(tempConstCounterIn == displayLightTime)
            {
              lcd.setCursor(10, 1);
              lcd.print("  ");            // tendenz-pfeil löschen
               tempConstCounterIn++;
            }             
        }
        else
          tempConstCounterIn++;
      }

      
      // aussen sensor behandeln, wenn da
      for (uint8_t j = 1; j < deviceCount; j++) 
      {
        temp = sensors.getTempCByIndex(j);
        if(j==indexSensorAussen)                // nur für 2. sensor
        {
          checkAndSetOutput(temp);              // nur 2. sensor (out) schaltet ausgang
          if( abs(temp-tempSoutOld)> 0.1 )      // update alten wert, wenn wert geändert
          {
            lcd.setCursor(0, 2);
            lcd.print("Sout:");
            trimPosition(temp);
            lcd.print(temp, 1);                 // eine Nachkommastelle
            //lcd.print(", alt:");
            //if(tempSoutOld>=0) lcd.print(" ");// minus-zeichen ausgleichen
            //lcd.print(tempSoutOld, 1);        // alten wert mit eine Nachkommastelle anzeigen

            // tendenz 
            lcd.print("  ");
            if(temp > tempSoutOld)
              lcd.write(byte(1));               // Pfeil nach oben
            else
              lcd.write(byte(2));               // Pfeil nach unten

            tempSoutOld = temp;                 // merke neuen wert
            tempConstCounterOut = 0;            // reset konstant-zähler
          }
          else  // zählen wie lange wert schon konstant ist
          {
            if(tempConstCounterOut >= displayLightTime)
            {
                if(tempConstCounterOut == displayLightTime)
                {
                  lcd.setCursor(10, 2);
                  lcd.print("  ");              // tendenz-pfeil löschen
                  tempConstCounterOut++;
                }             
            }
            else
              tempConstCounterOut++;
          }
        }
      }

      //  Status es Ausgangs im Display updaten
      lcd.setCursor(17, 3);
      if(ausgang)
      {
        lcd.print("AN ");
      }
      else
      {
         lcd.print("AUS");
      }
    }
  }
}