#ifndef SPEAKER_H
#define SPEAKER_H

#include "config.h"

// RTTTL Note-Frequenzen (Oktave 0) - c, c#, d, d#, e, f, f#, g, g#, a, a#, b
static const uint16_t NOTE_FREQ_BASE[] = {
  262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494
};

// Note-Name zu Index Mapping: c=0, d=2, e=4, f=5, g=7, a=9, b=11
static int8_t noteNameToIndex(char n) {
  switch (n) {
    case 'c': return 0;
    case 'd': return 2;
    case 'e': return 4;
    case 'f': return 5;
    case 'g': return 7;
    case 'a': return 9;
    case 'b': return 11;
    default:  return -1;
  }
}

// State Machine
enum SpeakerState { SPK_IDLE, SPK_PLAYING, SPK_PAUSE };

static SpeakerState spkState = SPK_IDLE;
static const char* spkMelody = nullptr;
static int spkPos = 0;
static unsigned long spkNoteStart = 0;
static unsigned long spkNoteDuration = 0;

// RTTTL Defaults
static int spkDefaultDuration = 4;
static int spkDefaultOctave = 6;
static int spkBPM = 63;
static unsigned long spkWholeNote = 0; // ms fuer ganze Note

static bool spkAttached = false;

// LEDC Channel
#define SPK_LEDC_CHAN 0

void speakerInit() {
  // Nichts noetig - attach/detach on demand
}

void speakerStop() {
  if (spkAttached) {
    ledcDetach(SPEAKER_PIN);
    spkAttached = false;
  }
  spkState = SPK_IDLE;
  spkMelody = nullptr;
}

// RTTTL Header parsen: name:d=4,o=6,b=63:
static void parseRTTTLHeader(const char* rtttl) {
  // Name ueberspringen (bis zum ersten ':')
  const char* p = rtttl;
  while (*p && *p != ':') p++;
  if (*p == ':') p++;

  // Defaults parsen
  spkDefaultDuration = 4;
  spkDefaultOctave = 6;
  spkBPM = 63;

  while (*p && *p != ':') {
    if (*p == 'd' && *(p + 1) == '=') {
      p += 2;
      spkDefaultDuration = atoi(p);
      while (*p >= '0' && *p <= '9') p++;
    } else if (*p == 'o' && *(p + 1) == '=') {
      p += 2;
      spkDefaultOctave = atoi(p);
      while (*p >= '0' && *p <= '9') p++;
    } else if (*p == 'b' && *(p + 1) == '=') {
      p += 2;
      spkBPM = atoi(p);
      while (*p >= '0' && *p <= '9') p++;
    } else {
      p++;
    }
  }
  if (*p == ':') p++;

  spkWholeNote = (60UL * 1000UL * 4UL) / spkBPM;
  spkPos = (int)(p - rtttl);
}

// Naechste Note aus RTTTL parsen, Frequenz und Dauer setzen
// Return: true = Note gefunden, false = Ende
static bool parseNextNote(uint16_t& freq, unsigned long& dur) {
  if (!spkMelody || spkMelody[spkPos] == '\0') return false;

  const char* p = &spkMelody[spkPos];

  // Whitespace/Kommas ueberspringen
  while (*p == ',' || *p == ' ') p++;
  if (*p == '\0') return false;

  // Duration (optional)
  int duration = 0;
  while (*p >= '0' && *p <= '9') {
    duration = duration * 10 + (*p - '0');
    p++;
  }
  if (duration == 0) duration = spkDefaultDuration;

  // Note
  char note = 0;
  if (*p >= 'a' && *p <= 'g') {
    note = *p;
    p++;
  } else if (*p == 'p' || *p == 'P') {
    // Pause
    note = 'p';
    p++;
  } else {
    // Unbekanntes Zeichen, ueberspringen
    p++;
    spkPos = (int)(p - spkMelody);
    return parseNextNote(freq, dur);
  }

  // Sharp (#)
  bool sharp = false;
  if (*p == '#') {
    sharp = true;
    p++;
  }

  // Dotted (.)
  bool dotted = false;
  if (*p == '.') {
    dotted = true;
    p++;
  }

  // Octave (optional)
  int octave = spkDefaultOctave;
  if (*p >= '0' && *p <= '9') {
    octave = *p - '0';
    p++;
  }

  // Dotted kann auch nach Oktave kommen
  if (*p == '.') {
    dotted = true;
    p++;
  }

  spkPos = (int)(p - spkMelody);

  // Dauer berechnen
  dur = spkWholeNote / duration;
  if (dotted) dur = dur * 3 / 2;

  // Frequenz berechnen
  if (note == 'p') {
    freq = 0; // Pause
  } else {
    int8_t ni = noteNameToIndex(note);
    if (ni < 0) { freq = 0; return true; }
    if (sharp) ni++;
    if (ni > 11) ni = 11;

    // Basis ist Oktave 4, skalieren
    int diff = octave - 4;
    uint32_t f = NOTE_FREQ_BASE[ni];
    if (diff > 0) {
      f <<= diff;
    } else if (diff < 0) {
      f >>= (-diff);
    }
    freq = (uint16_t)f;
  }

  return true;
}

void speakerPlayMelody(const char* rtttl) {
  if (!rtttl || rtttl[0] == '\0') return;
  if (!config.speakerEnabled) return;

  speakerStop();
  spkMelody = rtttl;
  parseRTTTLHeader(rtttl);

  // Erste Note starten
  uint16_t freq;
  unsigned long dur;
  if (parseNextNote(freq, dur)) {
    spkNoteStart = millis();
    spkNoteDuration = dur;
    if (freq > 0) {
      ledcAttachChannel(SPEAKER_PIN, freq, 8, SPK_LEDC_CHAN);
      ledcWrite(SPEAKER_PIN, 128); // 50% duty
      spkAttached = true;
    } else {
      if (spkAttached) { ledcDetach(SPEAKER_PIN); spkAttached = false; }
    }
    spkState = SPK_PLAYING;
  }
}

void speakerPlayFail() {
  speakerPlayMelody(config.failMelody);
}

void speakerPlayOk() {
  speakerPlayMelody(config.okMelody);
}

void speakerLoop() {
  if (spkState == SPK_IDLE) return;

  unsigned long now = millis();
  if (now - spkNoteStart < spkNoteDuration) return;

  // Aktuelle Note fertig - naechste Note
  uint16_t freq;
  unsigned long dur;
  if (parseNextNote(freq, dur)) {
    spkNoteStart = now;
    spkNoteDuration = dur;
    if (freq > 0) {
      if (spkAttached) {
        // Frequenz aendern
        ledcDetach(SPEAKER_PIN);
      }
      ledcAttachChannel(SPEAKER_PIN, freq, 8, SPK_LEDC_CHAN);
      ledcWrite(SPEAKER_PIN, 128);
      spkAttached = true;
    } else {
      // Pause
      if (spkAttached) { ledcDetach(SPEAKER_PIN); spkAttached = false; }
    }
  } else {
    // Melodie fertig
    speakerStop();
  }
}

#endif
