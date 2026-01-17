# Mixer Automat de Lichide

Acesta este un proiect realizat pentru disciplina Proiectarea cu Microprocesoare (PMP) la Universitatea Tehnică din Cluj-Napoca, Facultatea de Automatică și Calculatoare.

## 📜 Descriere Proiect

Proiectul implementează un sistem automat de mixare a două lichide (A și B) în proporții configurabile. Sistemul automatizează procesul de dozare, care manual este predispus la erori umane și consumator de timp, oferind precizie, repetabilitate și flexibilitate.

Utilizatorul poate selecta:
- **Volumul total dorit**: între 10ml și 500ml
- **Raportul procentual**: dintre cele două lichide (0-100%)

Interacțiunea se realizează printr-un meniu afișat pe un ecran LCD și controlat prin 5 butoane.

## ✨ Funcționalități

- **Control independent** al celor două pompe DC.
- **Meniu navigabil** cu 5 butoane (UP, DOWN, LEFT, RIGHT, ENTER).
- **Mod Manual**: Permite ajustarea volumului total (10-500ml) și a raportului A/B (0-100%).
- **Preseturi**: Include 5 preseturi predefinite pentru cele mai frecvente mixări.
- **Feedback vizual**: Afișează progresul mixării în timp real (0-100%) pe ecranul LCD.
- **Anulare**: Oferă posibilitatea de a anula procesul de mixare în orice moment.
- **Răspuns rapid**: Utilizează un sistem de întreruperi pentru un răspuns instantaneu la apăsarea butoanelor.

## 🛠️ Componente Hardware

| ID      | Componentă              | Cant. | Rol în Proiect                  |
|---------|-------------------------|-------|---------------------------------|
| U1      | Arduino Uno R3          | 1     | Microcontroller principal       |
| U2      | Driver L298N            | 1     | Punte H pentru controlul pompelor|
| M1, M2  | Pompă DC (motor)        | 2     | Dozare lichide A și B           |
| LCD1    | LCD 16x2 I2C (PCF8574)  | 1     | Afișare meniu și status         |
| R_POT   | Potențiometru 10kΩ      | 1     | Ajustare valori în modul manual |
| S1-S5   | Buton (pushbutton)      | 5     | Navigare meniu                  |

## 💻 Arhitectură Software

Software-ul, dezvoltat în **Arduino IDE**, este structurat ca o **mașină de stări finite (FSM)** cu 5 stări distincte pentru o gestionare clară a logicii:
1.  `MENU_MAIN` - Meniul principal (selecție Manual/Preset)
2.  `MENU_MANUAL` - Modul de configurare manuală a volumului și procentului.
3.  `MENU_PRESET` - Modul de selecție a preseturilor.
4.  `STATE_MIXING` - Starea de mixare activă (pompele sunt în funcțiune).
5.  `STATE_FINISHED` - Starea de finalizare a mixării.

Dozarea se bazează pe **control temporal**, unde fiecare pompă funcționează un timp proporțional cu volumul de lichid necesar, folosind o constantă de calibrare de `40 ms/ml`.

## 🔌 Schema Circuitului

Schema Fritzing a conexiunilor hardware este disponibilă în fișierul `l298n-arduino.fzz` și poate fi vizualizată în imaginea de mai jos.

![Schema electrică](l298n-arduino_bb.png)

## 🗂️ Fișiere din Repository

- `MixerMotorDriver.ino`: Codul sursă principal pentru Arduino.
- `Documentatie_PMP.pdf`: Documentația completă a proiectului.
- `l298n-arduino.fzz`: Fișierul sursă Fritzing pentru schema electrică.
- `l298n-arduino_bb.png`: Imaginea schemei electrice.
- `Video_demonstrativ.mp4`: Un video demonstrativ cu funcționarea sistemului.

## 🚀 Posibile Îmbunătățiri

- Adăugarea unor senzori de debit pentru a crea un sistem de control în buclă închisă, crescând precizia.
- Implementarea controlului PWM pentru a regla viteza pompelor.
- Salvarea de preseturi personalizate în memoria EEPROM.
- Adăugarea unei interfețe wireless (Bluetooth/Wi-Fi) pentru control de la distanță.
