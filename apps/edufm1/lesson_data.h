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
    { LE_Q_FIND, 0, 0, 60, 0, "FIND C4", 0, "C4 IS MIDDLE C.", 0, 0 },
    { LE_Q_FIND, 0, 0, 64, 0, "FIND E4", 0, "E4 IS THE E ABOVE C4.", 0, 0 },
    { LE_Q_FIND, 0, 0, 67, 0, "FIND G4", 0, "G4 IS A FIFTH ABOVE C4.", 0, 0 },
    { LE_Q_FIND, 0, 0, 69, 0, "FIND A4", 0, "A4 IS THE 440 HZ A.", 0, 0 },
    { LE_Q_FIND, 0, 0, 72, 0, "FIND C5", 0, "C5 IS ONE OCTAVE ABOVE C4.", 0, 0 }
};

/* Lesson 1: SCALE */
static const char *const l1_c1_lines[] = {
    "A SEMITONE IS ONE KEY.",
    "A WHOLE STEP IS TWO KEYS.",
    "MAJOR SCALE STEPS:",
    "2 2 1 2 2 2 1"
};
static const char *const l1_c2_lines[] = {
    "C MAJOR: C D E F G A B C.",
    "E-F AND B-C ARE HALF STEPS.",
    "PLAY: HEAR THE SCALE."
};
static const le_card_t l1_cards[] = {
    { l1_c1_lines, 4 },
    { l1_c2_lines, 3 }
};
static const le_note_t l1_intro_audio[] = {
    { 60, 0, 250 }, { 62, 300, 250 }, { 64, 600, 250 }, { 65, 900, 250 },
    { 67, 1200, 250 }, { 69, 1500, 250 }, { 71, 1800, 250 }, { 72, 2100, 250 }
};
static const char *const l1_q1_opts[] = { "C-D", "E-F", "B-C", "F#-G" };
static const char *const l1_q3_opts[] = { "F", "F#", "G", "E" };
static const le_question_t l1_qs[] = {
    { LE_Q_CHOICE, 4, 0, 0, 0, "WHICH PAIR IS A WHOLE STEP?", l1_q1_opts, "C TO D IS TWO KEYS.", 0, 0 },
    { LE_Q_FIND, 0, 0, 62, 0, "FIND D4", 0, "D4 IS 2 KEYS ABOVE C4.", 0, 0 },
    { LE_Q_CHOICE, 4, 0, 0, 0, "C D E _ : WHAT COMES NEXT?", l1_q3_opts, "C MAJOR USES F NATURAL.", 0, 0 },
    { LE_Q_FIND, 0, 0, 65, 0, "FIND F4", 0, "F4 IS A HALF STEP ABOVE E4.", 0, 0 },
    { LE_Q_FIND, 0, 0, 72, 0, "FIND C5", 0, "C5 COMPLETES THE SCALE.", 0, 0 }
};

/* Lesson 2: INTERVALS */
static const char *const l2_c1_lines[] = {
    "AN INTERVAL IS THE DISTANCE",
    "BETWEEN TWO NOTES.",
    "COUNT THE STEPS, OR HEAR IT."
};
static const char *const l2_c2_lines[] = {
    "P8 = TWELVE SEMITONES.",
    "P5 = SEVEN.  P4 = FIVE.",
    "MAJ3 = FOUR.  MIN3 = THREE.",
    "PLAY: HEAR EACH ONE."
};
static const le_card_t l2_cards[] = {
    { l2_c1_lines, 3 },
    { l2_c2_lines, 4 }
};
static const le_note_t l2_intro_audio[] = {
    { 60, 0, 250 }, { 72, 300, 250 }, { 60, 900, 250 }, { 67, 1200, 250 },
    { 60, 1800, 250 }, { 65, 2100, 250 }, { 60, 2700, 250 }, { 64, 3000, 250 },
    { 60, 3600, 250 }, { 63, 3900, 250 }
};
static const char *const l2_q1_opts[] = { "P8", "P5", "P4", "MAJ3" };
static const char *const l2_q2_opts[] = { "P4", "P5", "P8", "MAJ3" };
static const char *const l2_q3_opts[] = { "MAJ3", "MIN3", "P4", "P5" };
static const char *const l2_q4_opts[] = { "MIN3", "MAJ3", "P4", "P5" };
static const char *const l2_q5_opts[] = { "MAJ3", "P4", "MIN3", "P5" };
static const le_note_t l2_q1_audio[] = { { 60, 0, 350 }, { 72, 300, 350 } };
static const le_note_t l2_q2_audio[] = { { 60, 0, 350 }, { 67, 300, 350 } };
static const le_note_t l2_q3_audio[] = { { 60, 0, 350 }, { 65, 300, 350 } };
static const le_note_t l2_q4_audio[] = { { 60, 0, 350 }, { 64, 300, 350 } };
static const le_note_t l2_q5_audio[] = { { 60, 0, 350 }, { 63, 300, 350 } };
static const le_question_t l2_qs[] = {
    { LE_Q_CHOICE, 4, 0, 0, 0, "WHICH INTERVAL?", l2_q1_opts, "C4 TO C5 IS AN OCTAVE.", l2_q1_audio, 2 },
    { LE_Q_CHOICE, 4, 1, 0, 0, "WHICH INTERVAL?", l2_q2_opts, "C4 TO G4 IS A FIFTH.", l2_q2_audio, 2 },
    { LE_Q_CHOICE, 4, 2, 0, 0, "WHICH INTERVAL?", l2_q3_opts, "C4 TO F4 IS A FOURTH.", l2_q3_audio, 2 },
    { LE_Q_CHOICE, 4, 1, 0, 0, "WHICH INTERVAL?", l2_q4_opts, "C4 TO E4 IS A MAJOR 3RD.", l2_q4_audio, 2 },
    { LE_Q_CHOICE, 4, 2, 0, 0, "WHICH INTERVAL?", l2_q5_opts, "C4 TO Eb4 IS A MINOR 3RD.", l2_q5_audio, 2 }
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
    { LE_Q_CHOICE, 2, 0, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "C E G IS C MAJOR.", l3_q1_audio, 3 },
    { LE_Q_CHOICE, 2, 1, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "A C E IS A MINOR.", l3_q2_audio, 3 },
    { LE_Q_CHOICE, 2, 1, 0, 0, "MAJOR OR MINOR?", l3_yn_opts, "E G B IS E MINOR.", l3_q3_audio, 3 },
    { LE_Q_BUILD, 0, 0, 0, 0x091, "HOLD C MAJOR: C E G", 0, "C E G IS C MAJOR.", 0, 0 },
    { LE_Q_BUILD, 0, 0, 0, 0x211, "HOLD A MINOR: A C E", 0, "A C E IS A MINOR.", 0, 0 }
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
static const le_note_t l4_q3_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 65, 600, 450 }, { 69, 600, 450 }, { 72, 600, 450 },
    { 67, 1200, 450 }, { 71, 1200, 450 }, { 74, 1200, 450 },
    { 60, 1800, 450 }, { 64, 1800, 450 }, { 67, 1800, 450 }
};
static const le_note_t l4_q4_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 67, 600, 450 }, { 71, 600, 450 }, { 74, 600, 450 },
    { 57, 1200, 450 }, { 60, 1200, 450 }, { 64, 1200, 450 },
    { 65, 1800, 450 }, { 69, 1800, 450 }, { 72, 1800, 450 }
};
static const le_note_t l4_q5_audio[] = {
    { 60, 0, 450 }, { 64, 0, 450 }, { 67, 0, 450 },
    { 65, 600, 450 }, { 69, 600, 450 }, { 72, 600, 450 },
    { 67, 1200, 450 }, { 71, 1200, 450 }, { 74, 1200, 450 },
    { 60, 1800, 450 }, { 64, 1800, 450 }, { 67, 1800, 450 }
};
static const le_question_t l4_qs[] = {
    { LE_Q_CHOICE, 2, 0, 0, 0, "WHICH PROGRESSION?", l4_opts, "P1: I-IV-V-I.", l4_q1_audio, 12 },
    { LE_Q_CHOICE, 2, 1, 0, 0, "WHICH PROGRESSION?", l4_opts, "P2: I-V-vi-IV.", l4_q2_audio, 12 },
    { LE_Q_CHOICE, 2, 0, 0, 0, "WHICH PROGRESSION?", l4_opts, "P1: I-IV-V-I.", l4_q3_audio, 12 },
    { LE_Q_CHOICE, 2, 1, 0, 0, "WHICH PROGRESSION?", l4_opts, "P2: I-V-vi-IV.", l4_q4_audio, 12 },
    { LE_Q_CHOICE, 2, 0, 0, 0, "WHICH PROGRESSION?", l4_opts, "P1: I-IV-V-I.", l4_q5_audio, 12 }
};

static const le_lesson_t EDU_LESSONS[5] = {
    { "NOTES", l0_cards, 2, l0_intro_audio, 4, l0_qs, 5 },
    { "SCALE", l1_cards, 2, l1_intro_audio, 8, l1_qs, 5 },
    { "INTERVALS", l2_cards, 2, l2_intro_audio, 10, l2_qs, 5 },
    { "TRIADS", l3_cards, 2, l3_intro_audio, 6, l3_qs, 5 },
    { "PROGRESSIONS", l4_cards, 2, l4_intro_audio, 24, l4_qs, 5 }
};
static const le_book_t EDU_BOOK = { EDU_LESSONS, 5 };
