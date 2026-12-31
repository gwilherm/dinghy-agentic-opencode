/* SPDX-License-Identifier: GPL-3.0-only */
/* lesson_data.h: EduFM-1 lesson content as pure static const tables. No code or functions. */
#pragma once
#include "lesson_engine.h"

/* Lesson 0: NOTES */
static const char *const l0_c1_lines[] = {
    "THE KEYBOARD HAS 27 KEYS",
    "FROM F3 UP TO G5.",
    "7 LETTERS REPEAT: A TO G.",
    "THE NUMBER SAYS THE OCTAVE."
};
static const char *const l0_c2_lines[] = {
    "C4 IS MIDDLE C.",
    "PLAY: HEAR C4 E4 G4 C5.",
    "THEN FIND THE NOTES ASKED."
};
static const le_card_t l0_cards[] = {
    { l0_c1_lines, 4 },
    { l0_c2_lines, 3 }
};
static const le_note_t l0_intro_audio[] = {
    { 60, 0, 300 }, { 64, 400, 300 }, { 67, 800, 300 }, { 72, 1200, 300 }
};
static const le_question_t l0_qs[] = {
    { LE_Q_FIND, 0, 0, 60, 0, 0, "FIND C4", 0, "C4 IS MIDDLE C.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 64, 0, 0, "FIND E4", 0, "E4 IS THE E ABOVE C4.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 67, 0, 0, "FIND G4", 0, "G4 IS A FIFTH ABOVE C4.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 69, 0, 0, "FIND A4", 0, "A4 IS THE 440 HZ A.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 72, 0, 0, "FIND C5", 0, "C5 IS ONE OCTAVE ABOVE C4.", 0, 0, 0, 0 }
};

/* Lesson 1: SCALES */
static const char *const l1_c1_lines[] = {
    "A SEMITONE IS ONE KEY.",
    "A WHOLE STEP IS TWO KEYS.",
    "MAJOR SCALE STEPS:",
    "2 2 1 2 2 2 1"
};
static const char *const l1_c2_lines[] = {
    "C MAJOR: C D E F G A B C.",
    "E-F AND B-C ARE HALF STEPS.",
    "TOGGLE KEYS. SEL TO SUBMIT.",
    "PLAY: HEAR THE SCALE."
};
static const le_card_t l1_cards[] = {
    { l1_c1_lines, 4 },
    { l1_c2_lines, 4 }
};
static const le_note_t l1_intro_audio[] = {
    { 60, 0, 250 }, { 62, 300, 250 }, { 64, 600, 250 }, { 65, 900, 250 },
    { 67, 1200, 250 }, { 69, 1500, 250 }, { 71, 1800, 250 }, { 72, 2100, 250 }
};
static const le_question_t l1_qs[] = {
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x000D5A80u, "TOGGLE C MAJOR: C4-C5", 0, "C MAJOR HAS NO SHARPS.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00006AD4u, "TOGGLE G MAJOR: G3-G4", 0, "G MAJOR HAS F#.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00001AB5u, "TOGGLE F MAJOR: F3-F4", 0, "F MAJOR HAS Bb.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00356A00u, "TOGGLE D MAJOR: D4-D5", 0, "D MAJOR HAS F# AND C#.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x0001AB50u, "TOGGLE A MAJOR: A3-A4", 0, "A MAJOR HAS F#, C#, G#.", 0, 0, 0, 0 }
};

/* Lesson 2: INTERVALS (Level 1) */
static const char *const l2_c1_lines[] = {
    "AN INTERVAL IS THE DISTANCE",
    "BETWEEN TWO NOTES.",
    "COUNT THE STEPS TO FIND IT."
};
static const char *const l2_c2_lines[] = {
    "P5 = SEVEN SEMITONES.",
    "MIN3 = THREE.  MAJ3 = FOUR.",
    "P4 = FIVE.  P8 = TWELVE.",
    "PRESS THE SECOND NOTE."
};
static const le_card_t l2_cards[] = {
    { l2_c1_lines, 3 },
    { l2_c2_lines, 4 }
};
static const le_note_t l2_intro_audio[] = {
    { 60, 0, 250 }, { 67, 300, 250 },
    { 60, 900, 250 }, { 63, 1200, 250 },
    { 60, 1800, 250 }, { 72, 2100, 250 },
    { 60, 2700, 250 }, { 64, 3000, 250 },
    { 60, 3600, 250 }, { 65, 3900, 250 }
};
static const le_question_t l2_qs[] = {
    { LE_Q_FIND, 0, 0, 67, 0, 0, "PRESS P5 ABOVE C4", 0, "C4 TO G4 IS A FIFTH.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 63, 0, 0, "PRESS MIN3 ABOVE C4", 0, "C4 TO Eb4 IS A MINOR 3RD.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 72, 0, 0, "PRESS P8 ABOVE C4", 0, "C4 TO C5 IS AN OCTAVE.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 64, 0, 0, "PRESS MAJ3 ABOVE C4", 0, "C4 TO E4 IS A MAJOR 3RD.", 0, 0, 0, 0 },
    { LE_Q_FIND, 0, 0, 65, 0, 0, "PRESS P4 ABOVE C4", 0, "C4 TO F4 IS A FOURTH.", 0, 0, 0, 0 }
};

/* Lesson 3: TRIADS */
static const char *const l3_c1_lines[] = {
    "A TRIAD IS THREE NOTES:",
    "ROOT, THIRD, AND FIFTH.",
    "C E G IS C MAJOR.",
    "A C E IS A MINOR."
};
static const char *const l3_c2_lines[] = {
    "MAJOR HAS A MAJOR THIRD (4).",
    "MINOR HAS A MINOR THIRD (3).",
    "PLAY: HEAR BOTH."
};
static const le_card_t l3_cards[] = {
    { l3_c1_lines, 4 },
    { l3_c2_lines, 3 }
};
static const le_note_t l3_intro_audio[] = {
    { 60, 0, 500 }, { 64, 0, 500 }, { 67, 0, 500 },
    { 57, 900, 500 }, { 60, 900, 500 }, { 64, 900, 500 }
};
static const char *const l3_yn_opts[] = { "MAJOR", "MINOR" };
static const le_note_t l3_q1_audio[] = {
    { 60, 0, 600 }, { 64, 0, 600 }, { 67, 0, 600 }
};
static const le_note_t l3_q2_audio[] = {
    { 57, 0, 600 }, { 60, 0, 600 }, { 64, 0, 600 }
};
static const le_note_t l3_q3_audio[] = {
    { 64, 0, 600 }, { 67, 0, 600 }, { 71, 0, 600 }
};
static const le_question_t l3_qs[] = {
    { LE_Q_CHOICE, 2, 0, 0, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "C E G IS C MAJOR.", l3_q1_audio, 3, 0, 0 },
    { LE_Q_CHOICE, 2, 1, 0, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "A C E IS A MINOR.", l3_q2_audio, 3, 0, 0 },
    { LE_Q_CHOICE, 2, 1, 0, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "E G B IS E MINOR.", l3_q3_audio, 3, 0, 0 },
    { LE_Q_BUILD, 0, 0, 0, 0x091, 0, "HOLD C MAJOR: C E G", 0, "C E G IS C MAJOR.", 0, 0, 0, 0 },
    { LE_Q_BUILD, 0, 0, 0, 0x211, 0, "HOLD A MINOR: A C E", 0, "A C E IS A MINOR.", 0, 0, 0, 0 }
};

/* Lesson 4: PROGRESSIONS */
static const char *const l4_c1_lines[] = {
    "CHORDS IN A LOOP MAKE A",
    "PROGRESSION.",
    "IN C MAJOR:",
    "I=C  IV=F  V=G  vi=Am"
};
static const char *const l4_c2_lines[] = {
    "P1 = I-IV-V-I  (C F G C)",
    "P2 = I-V-vi-IV  (C G Am F)",
    "PLAY: HEAR EACH ONE."
};
static const le_card_t l4_cards[] = {
    { l4_c1_lines, 4 },
    { l4_c2_lines, 3 }
};
static const le_note_t l4_intro_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 65, 600, 450 }, { 69, 600, 450 }, { 72, 600, 450 },
    { 67, 1200, 450 }, { 71, 1200, 450 }, { 74, 1200, 450 },
    { 60, 1800, 450 }, { 64, 1800, 450 }, { 67, 1800, 450 },
    { 60, 2800, 450 }, { 64, 2800, 450 }, { 67, 2800, 450 },
    { 67, 3400, 450 }, { 71, 3400, 450 }, { 74, 3400, 450 },
    { 57, 4000, 450 }, { 60, 4000, 450 }, { 64, 4000, 450 },
    { 65, 4600, 450 }, { 69, 4600, 450 }, { 72, 4600, 450 }
};
static const char *const l4_opts[] = { "P1", "P2" };
static const le_note_t l4_q1_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 65, 600, 450 }, { 69, 600, 450 }, { 72, 600, 450 },
    { 67, 1200, 450 }, { 71, 1200, 450 }, { 74, 1200, 450 },
    { 60, 1800, 450 }, { 64, 1800, 450 }, { 67, 1800, 450 }
};
static const le_note_t l4_q2_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 67, 600, 450 }, { 71, 600, 450 }, { 74, 600, 450 },
    { 57, 1200, 450 }, { 60, 1200, 450 }, { 64, 1200, 450 },
    { 65, 1800, 450 }, { 69, 1800, 450 }, { 72, 1800, 450 }
};
static const le_question_t l4_qs[] = {
    { LE_Q_CHOICE, 2, 0, 0, 0, 0, "WHICH PROGRESSION?", l4_opts, "P1: I-IV-V-I.", l4_q1_audio, 12, 0, LE_QF_PROG },
    { LE_Q_CHOICE, 2, 1, 0, 0, 0, "WHICH PROGRESSION?", l4_opts, "P2: I-V-vi-IV.", l4_q2_audio, 12, 0, LE_QF_PROG }
};

/* Lesson 5: NOTES BY EAR (Level 2) */
static const char *const l5_c1_lines[] = {
    "LISTEN TO ONE NOTE.",
    "FIND IT ON THE KEYS.",
    "PRESS PLAY TO HEAR IT AGAIN."
};
static const char *const l5_c2_lines[] = {
    "SHARPS ARE THE BLACK KEYS.",
    "LISTEN FIRST, THEN PRESS.",
    "NO HINTS. TRUST YOUR EAR."
};
static const le_card_t l5_cards[] = {
    { l5_c1_lines, 3 },
    { l5_c2_lines, 3 }
};
static const le_note_t l5_q1_audio[] = { { 67, 0, 500 } };
static const le_note_t l5_q2_audio[] = { { 65, 0, 500 } };
static const le_note_t l5_q3_audio[] = { { 73, 0, 500 } };
static const le_note_t l5_q4_audio[] = { { 62, 0, 500 } };
static const le_note_t l5_q5_audio[] = { { 69, 0, 500 } };
static const le_question_t l5_qs[] = {
    { LE_Q_FIND, 0, 0, 67, 0, 0, "FIND THE NOTE YOU HEAR", 0, "THAT NOTE IS G4.", l5_q1_audio, 1, 0, 0 },
    { LE_Q_FIND, 0, 0, 65, 0, 0, "FIND THE NOTE YOU HEAR", 0, "THAT NOTE IS F4.", l5_q2_audio, 1, 0, 0 },
    { LE_Q_FIND, 0, 0, 73, 0, 0, "FIND THE NOTE YOU HEAR", 0, "THAT NOTE IS C#5.", l5_q3_audio, 1, 0, 0 },
    { LE_Q_FIND, 0, 0, 62, 0, 0, "FIND THE NOTE YOU HEAR", 0, "THAT NOTE IS D4.", l5_q4_audio, 1, 0, 0 },
    { LE_Q_FIND, 0, 0, 69, 0, 0, "FIND THE NOTE YOU HEAR", 0, "THAT NOTE IS A4.", l5_q5_audio, 1, 0, 0 }
};

/* Lesson 6: MINOR SCALE (Level 2) */
static const char *const l6_c1_lines[] = {
    "NATURAL MINOR STEPS:",
    "2 1 2 2 1 2 2",
    "A MINOR USES WHITE KEYS:",
    "A B C D E F G A"
};
static const char *const l6_c2_lines[] = {
    "THE HALF STEPS ARE",
    "B-C AND E-F.",
    "TOGGLE KEYS. SEL TO SUBMIT.",
    "PLAY: HEAR THE SCALE."
};
static const le_card_t l6_cards[] = {
    { l6_c1_lines, 4 },
    { l6_c2_lines, 4 }
};
static const le_note_t l6_intro_audio[] = {
    { 57, 0, 250 }, { 59, 300, 250 }, { 60, 600, 250 }, { 62, 900, 250 },
    { 64, 1200, 250 }, { 65, 1500, 250 }, { 67, 1800, 250 }, { 69, 2100, 250 }
};
static const le_question_t l6_qs[] = {
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00015AD0u, "TOGGLE A MINOR: A3-A4", 0, "A MINOR HAS NO SHARPS.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00AD6800u, "TOGGLE E MINOR: E4-E5", 0, "E MINOR HAS F#.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x002B5A00u, "TOGGLE D MINOR: D4-D5", 0, "D MINOR HAS Bb.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x000056B4u, "TOGGLE G MINOR: G3-G4", 0, "G MINOR HAS Bb AND Eb.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x000AD680u, "TOGGLE C MINOR: C4-C5", 0, "C MINOR HAS Eb, Ab, Bb.", 0, 0, 0, 0 }
};

/* Lesson 7: INTERVALS (Level 2) */
static const char *const l7_c1_lines[] = {
    "AN INTERVAL IS THE DISTANCE",
    "BETWEEN TWO NOTES.",
    "LISTEN AND NAME IT."
};
static const char *const l7_c2_lines[] = {
    "P5 = SEVEN SEMITONES.",
    "MIN3 = THREE.  MAJ3 = FOUR.",
    "P4 = FIVE.  P8 = TWELVE.",
    "PLAY: HEAR EACH PAIR."
};
static const le_card_t l7_cards[] = {
    { l7_c1_lines, 3 },
    { l7_c2_lines, 4 }
};
static const le_note_t l7_intro_audio[] = {
    { 60, 0, 250 }, { 67, 300, 250 },
    { 60, 900, 250 }, { 63, 1200, 250 },
    { 60, 1800, 250 }, { 72, 2100, 250 },
    { 60, 2700, 250 }, { 64, 3000, 250 },
    { 60, 3600, 250 }, { 65, 3900, 250 }
};
static const char *const l7_q1_opts[] = { "P5", "MIN3", "MAJ3", "P8" };
static const char *const l7_q2_opts[] = { "MAJ3", "MIN3", "P4", "P5" };
static const char *const l7_q3_opts[] = { "P8", "P5", "P4", "MAJ3" };
static const char *const l7_q4_opts[] = { "MIN3", "MAJ3", "P4", "P5" };
static const char *const l7_q5_opts[] = { "MAJ3", "P4", "MIN3", "P5" };
static const le_note_t l7_q1_audio[] = { { 60, 0, 350 }, { 67, 300, 350 } };
static const le_note_t l7_q2_audio[] = { { 60, 0, 350 }, { 63, 300, 350 } };
static const le_note_t l7_q3_audio[] = { { 60, 0, 350 }, { 72, 300, 350 } };
static const le_note_t l7_q4_audio[] = { { 60, 0, 350 }, { 64, 300, 350 } };
static const le_note_t l7_q5_audio[] = { { 60, 0, 350 }, { 65, 300, 350 } };
static const le_question_t l7_qs[] = {
    { LE_Q_CHOICE, 4, 0, 0, 0, 0, "WHICH INTERVAL?", l7_q1_opts, "C4 TO G4 IS A FIFTH.", l7_q1_audio, 2, 0, 0 },
    { LE_Q_CHOICE, 4, 1, 0, 0, 0, "WHICH INTERVAL?", l7_q2_opts, "C4 TO Eb4 IS A MINOR 3RD.", l7_q2_audio, 2, 0, 0 },
    { LE_Q_CHOICE, 4, 0, 0, 0, 0, "WHICH INTERVAL?", l7_q3_opts, "C4 TO C5 IS AN OCTAVE.", l7_q3_audio, 2, 0, 0 },
    { LE_Q_CHOICE, 4, 1, 0, 0, 0, "WHICH INTERVAL?", l7_q4_opts, "C4 TO E4 IS A MAJOR 3RD.", l7_q4_audio, 2, 0, 0 },
    { LE_Q_CHOICE, 4, 1, 0, 0, 0, "WHICH INTERVAL?", l7_q5_opts, "C4 TO F4 IS A FOURTH.", l7_q5_audio, 2, 0, 0 }
};

/* Lesson 8: MODES (Level 3) */
static const char *const l8_c1_lines[] = {
    "MODES ARE THE MAJOR SCALE",
    "STARTED ON ANOTHER NOTE.",
    "ALL USE THE SAME WHITE KEYS.",
    "C IONIAN = C MAJOR."
};
static const char *const l8_c2_lines[] = {
    "D DORIAN  E PHRYGIAN",
    "F LYDIAN  G MIXOLYDIAN",
    "A AEOLIAN = NATURAL MINOR",
    "B LOCRIAN"
};
static const char *const l8_c3_lines[] = {
    "ALL ARE WHITE-KEY MODES.",
    "TOGGLE KEYS. SEL TO SUBMIT.",
    "PLAY: HEAR EACH MODE."
};
static const le_card_t l8_cards[] = {
    { l8_c1_lines, 4 },
    { l8_c2_lines, 4 },
    { l8_c3_lines, 3 }
};
static const le_note_t l8_intro_audio[] = {
    { 62, 0, 250 }, { 64, 300, 250 }, { 65, 600, 250 }, { 67, 900, 250 },
    { 69, 1200, 250 }, { 71, 1500, 250 }, { 72, 1800, 250 }, { 74, 2100, 250 }
};
static const le_question_t l8_qs[] = {
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x002D5A00u, "TOGGLE D DORIAN: D4-D5", 0, "D DORIAN: D E F G A B C D.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00AD5800u, "TOGGLE E PHRYGIAN: E4-E5", 0, "E PHRYGIAN STARTS ON E.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x01AD5000u, "TOGGLE F LYDIAN: F4-F5", 0, "F LYDIAN STARTS ON F.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x05AD4000u, "TOGGLE G MIXOLYDIAN: G4-G5", 0, "G MIXOLYDIAN STARTS ON G.", 0, 0, 0, 0 },
    { LE_Q_TOGGLE, 0, 0, 0, 0, 0x00015AD0u, "TOGGLE A AEOLIAN: A3-A4", 0, "A AEOLIAN IS A MINOR.", 0, 0, 0, 0 }
};

/* Lesson 9: INTERVALS (Level 3) */
static const char *const l9_c1_lines[] = {
    "LISTEN TO THE INTERVAL.",
    "THEN PRESS THE SECOND NOTE.",
    "USE PLAY TO HEAR IT AGAIN."
};
static const char *const l9_c2_lines[] = {
    "THE ROOT PLAYS FIRST.",
    "THE SECOND NOTE FOLLOWS.",
    "FIND IT ON THE KEYS."
};
static const le_card_t l9_cards[] = {
    { l9_c1_lines, 3 },
    { l9_c2_lines, 3 }
};
static const le_note_t l9_intro_audio[] = {
    { 62, 0, 250 }, { 69, 300, 250 },
    { 64, 900, 250 }, { 67, 1200, 250 },
    { 65, 1800, 250 }, { 77, 2100, 250 },
    { 67, 2700, 250 }, { 71, 3000, 250 },
    { 57, 3600, 250 }, { 62, 3900, 250 }
};
static const le_note_t l9_q1_audio[] = { { 62, 0, 350 }, { 69, 300, 350 } };
static const le_note_t l9_q2_audio[] = { { 64, 0, 350 }, { 67, 300, 350 } };
static const le_note_t l9_q3_audio[] = { { 65, 0, 350 }, { 77, 300, 350 } };
static const le_note_t l9_q4_audio[] = { { 67, 0, 350 }, { 71, 300, 350 } };
static const le_note_t l9_q5_audio[] = { { 57, 0, 350 }, { 62, 300, 350 } };
static const le_question_t l9_qs[] = {
    { LE_Q_FIND, 0, 0, 69, 0, 0, "PRESS THE SECOND NOTE", 0, "D4 TO A4 IS A FIFTH.", l9_q1_audio, 2, 0, 0 },
    { LE_Q_FIND, 0, 0, 67, 0, 0, "PRESS THE SECOND NOTE", 0, "E4 TO G4 IS A MINOR 3RD.", l9_q2_audio, 2, 0, 0 },
    { LE_Q_FIND, 0, 0, 77, 0, 0, "PRESS THE SECOND NOTE", 0, "F4 TO F5 IS AN OCTAVE.", l9_q3_audio, 2, 0, 0 },
    { LE_Q_FIND, 0, 0, 71, 0, 0, "PRESS THE SECOND NOTE", 0, "G4 TO B4 IS A MAJOR 3RD.", l9_q4_audio, 2, 0, 0 },
    { LE_Q_FIND, 0, 0, 62, 0, 0, "PRESS THE SECOND NOTE", 0, "A3 TO D4 IS A FOURTH.", l9_q5_audio, 2, 0, 0 }
};

static const le_lesson_t EDU_LESSONS[10] = {
    { "NOTES", l0_cards, 2, l0_intro_audio, 4, l0_qs, 5, 1, 0 },
    { "SCALES", l1_cards, 2, l1_intro_audio, 8, l1_qs, 5, 1, 0 },
    { "INTERVALS", l2_cards, 2, l2_intro_audio, 10, l2_qs, 5, 1, 0 },
    { "TRIADS", l3_cards, 2, l3_intro_audio, 6, l3_qs, 5, 1, 0 },
    { "PROGRESSIONS", l4_cards, 2, l4_intro_audio, 24, l4_qs, 2, 1, LE_LF_PROG },
    { "NOTES BY EAR", l5_cards, 2, 0, 0, l5_qs, 5, 0, 0 },
    { "MINOR SCALE", l6_cards, 2, l6_intro_audio, 8, l6_qs, 5, 1, 0 },
    { "INTERVALS", l7_cards, 2, l7_intro_audio, 10, l7_qs, 5, 1, 0 },
    { "MODES", l8_cards, 3, l8_intro_audio, 8, l8_qs, 5, 1, 0 },
    { "INTERVALS", l9_cards, 2, l9_intro_audio, 10, l9_qs, 5, 1, 0 }
};
static const le_level_t EDU_LEVELS[3] = {
    { "LEVEL 1", 0, 5 },
    { "LEVEL 2", 5, 3 },
    { "LEVEL 3", 8, 2 }
};
static const le_book_t EDU_BOOK = { EDU_LESSONS, 10, EDU_LEVELS, 3 };
