#include <Arduino.h>
#include "arduinoFFT.h"

// --- KONFIGURÁCIA ---
const int micPin = 36;                  // GPIO 36 (VP)
const uint16_t samples = 512;           // Musí to byť mocnina 2 (128, 256, 512, 1024)
const double samplingFrequency = 40000; // 40 kHz vzorkovanie = max 20 kHz audio

const int LED_BLUE = GPIO_NUM_15;  // RGB LED (BLUE) 15
const int LED_RED = GPIO_NUM_16;   // RGB LED (RED) 16
const int LED_GREEN = GPIO_NUM_17; // RGB LED (GREEN) 17

// Polia pre FFT
double vReal[samples];
double vImag[samples];

int bmin = 255;
int bmax = 0;
int mmin = 255;
int mmax = 0;
int hmin = 255;
int hmax = 0;

// Vytvorenie FFT objektu
ArduinoFFT<double> FFT = ArduinoFFT<double>(vReal, vImag, samples, samplingFrequency);

// Časovanie vzorkovania
unsigned int sampling_period_us;
unsigned long microseconds;

void setup()
{
  Serial.begin(115200);
  analogReadResolution(12);

  // Výpočet periódy v mikrosekundách (1000000 / 40000 = 25us)
  sampling_period_us = round(1000000 * (1.0 / samplingFrequency));
}

void loop()
{
  // 1. ODBER VZORIEK (SAMPLING)
  // Musíme čítať presne každých 25 mikrosekúnd, aby FFT fungovalo správne
  for (int i = 0; i < samples; i++)
  {
    microseconds = micros();

    // Odčítame "stred" (2048), aby vlna kmitala okolo 0 (+- hodnota)
    vReal[i] = analogRead(micPin) - 2048;
    vImag[i] = 0; // Imaginárna časť je pre audio 0

    // Čakanie do ďalšej vzorky pre presné časovanie
    while (micros() - microseconds < sampling_period_us)
    {
      // prázdny cyklus (wait)
    }
  }

  // 2. VÝPOČET FFT
  // Windowing: Zjemní okraje vzorky pre lepšiu presnosť
  FFT.windowing(FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  // Compute: Samotný výpočet
  FFT.compute(FFT_FORWARD);
  // Magnitude: Prevod na absolútne hodnoty (hlasitosť frekvencií)
  FFT.complexToMagnitude();

  // 3. SPRACOVANIE VÝSLEDKOV (Grouping)
  // FFT nám vráti 256 "košov" (bins). Zlúčime ich do 3 pásiem.
  // Bin šírka = 40000 / 512 = cca 78 Hz na jeden bin.

  double bass = 0;
  double mid = 0;
  double high = 0;

  // Cyklus ide len do samples/2, pretože druhá polovica je zrkadlová
  for (int i = 2; i < (samples / 2); i++)
  {
    double frequency = i * (samplingFrequency / samples);
    double magnitude = vReal[i];

    // Rozdelenie podľa frekvencie
    if (frequency > 50 && frequency < 250)
    {
      bass += magnitude;
    }
    else if (frequency >= 250 && frequency < 1000)
    {
      mid += magnitude;
    }
    else if (frequency >= 1000 && frequency < 10000)
    {
      high += magnitude;
    }
  }

  // Spriemerovanie a zmenšenie hodnôt pre krajší graf
  bass = bass / 50.0;
  mid = mid / 100.0;
  high = high / 100.0;

  // 4. VÝPIS PRE SERIAL PLOTTER

  if (bmin > bass)
    bmin = bass;
  if (mmin > mid)
    mmin = mid;
  if (hmin > high)
    hmin = high;
  if (bmax < bass)
    bmax = bass;
  if (mmax < mid)
    mmax = mid;
  if (hmax < high)
    hmax = high;
  /*Serial.print("Bass:");
  Serial.print(bass);
  Serial.print(",Mids:");
  Serial.print(mid);
  Serial.print(",Highs:");
  Serial.println(high);
  */
  Serial.printf("%d %d ... %d %d ... %d %d\n",bmin, bmax, mmin, mmax, hmin, hmax);
  analogWrite(LED_RED, bass-7);
  analogWrite(LED_GREEN, mid-51);
  analogWrite(LED_BLUE, 3*(high-64));

  // Krátka pauza, aby sme nezahltili sériovú linku
  // (FFT samotné už trvá nejaký čas)
}