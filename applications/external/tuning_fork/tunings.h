#ifndef TUNINGS_H
#define TUNINGS_H

#include <stdint.h>
#include "constants.h"
#include "types.h"
#include "notes.h"

// GUITAR
// 6 strings
const TUNING Guitar6Standard = {
    L10N_REF(Standard),
    {{"E4", E4, 1},
     {"B3", B3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"A2", A2, 5},
     {"E2", E2, 6}},
    6};

const TUNING Guitar6DropD = {
    L10N_REF(DropD),
    {{"E4", E4, 1},
     {"B3", B3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"A2", A2, 5},
     {"D2", D2, 6}},
    6};

const TUNING Guitar6DADGAD = {
    L10N_REF(Dadgad),
    {{"D4", D4, 1},
     {"A3", A3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"A2", A2, 5},
     {"D2", D2, 6}},
    6};

const TUNING Guitar6D = {
    L10N_REF(StandardD),
    {{"D4", D4, 1},
     {"A3", A3, 2},
     {"F3", F3, 3},
     {"C3", C3, 4},
     {"G2", G2, 5},
     {"D2", D2, 6}},
    6};

const TUNING Guitar6CGCFGCSharp = {
    L10N_REF(Cssus4),
    {{"C#4", Cs4, 1},
     {"G#3", Gs3, 2},
     {"F#3", Fs3, 3},
     {"C#3", Cs3, 4},
     {"G#2", Gs2, 5},
     {"C#2", Cs2, 6}},
    6};

const TUNING Guitar6DropC = {
    L10N_REF(DropC),
    {{"D4", D4, 1},
     {"A3", A3, 2},
     {"F3", F3, 3},
     {"C3", C3, 4},
     {"G2", G2, 5},
     {"C2", C2, 6}},
    6};

const TUNING Guitar6CGCFGC = {
    L10N_REF(Csus4),
    {{"C4", C4, 1},
     {"G3", G3, 2},
     {"F3", F3, 3},
     {"C3", C3, 4},
     {"G2", G2, 5},
     {"C2", C2, 6}},
    6};

// 7 strings
const TUNING Guitar7Standard = {
    L10N_REF(Standard),
    {{"E4", E4, 1},
     {"B3", B3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"A2", A2, 5},
     {"E2", E2, 6},
     {"B1", B1, 7}},
    7};

const TUNING Guitar7DropA = {
    L10N_REF(DropA),
    {{"E4", E4, 1},
     {"B3", B3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"A2", A2, 5},
     {"E2", E2, 6},
     {"A1", A1, 7}},
    7};

const TUNING Guitar7A = {
    L10N_REF(StandardA),
    {{"D4", D4, 1},
     {"A3", A3, 2},
     {"F3", F3, 3},
     {"C3", C3, 4},
     {"G2", G2, 5},
     {"D2", D2, 6},
     {"A1", A1, 7}},
    7};

// BASS
// 4 strings
const TUNING Bass4Standard = {
    L10N_REF(Standard),
    {{"G2", G2, 1}, {"D2", D2, 2}, {"A1", A1, 3}, {"E1", E1, 4}},
    4};

const TUNING Bass4Tenor = {
    L10N_REF(Tenor),
    {{"C3", C3, 1}, {"G2", G2, 2}, {"D2", D2, 3}, {"A1", A1, 4}},
    4};

const TUNING Bass4DropD = {
    L10N_REF(DropD),
    {{"G2", G2, 1}, {"D2", D2, 2}, {"A1", A1, 3}, {"D1", D1, 4}},
    4};

const TUNING Bass4D = {
    L10N_REF(StandardD),
    {{"F2", F2, 1}, {"C2", C2, 2}, {"G1", G1, 3}, {"D1", D1, 4}},
    4};

const TUNING Bass4DropCSharp = {
    L10N_REF(DropCs),
    {{"F#2", Fs2, 1},
     {"C#2", Cs2, 2},
     {"G#1", Gs1, 3},
     {"C#1", Cs1, 4}},
    4};

const TUNING Bass4DropC = {
    L10N_REF(DropC),
    {{"F2", F2, 1}, {"C2", C2, 2}, {"G1", G1, 3}, {"C1", C1, 4}},
    4};

// 5 strings
const TUNING Bass5Standard = {
    L10N_REF(Standard),
    {{"G2", G2, 1},
     {"D2", D2, 2},
     {"A1", A1, 3},
     {"E1", E1, 4},
     {"B0", B0, 5}},
    5};

const TUNING Bass5Tenor = {
    L10N_REF(Tenor),
    {{"C3", C3, 1},
     {"G2", G2, 2},
     {"D2", D2, 3},
     {"A1", A1, 4},
     {"E1", E1, 5}},
    5};

const TUNING Bass5DropA = {
    L10N_REF(DropA),
    {{"G2", G2, 1},
     {"D2", D2, 2},
     {"A1", A1, 3},
     {"E1", E1, 4},
     {"A0", A0, 5}},
    5};

// UKULELE
// 4 strings
const TUNING Ukulele4Standard = {
    L10N_REF(Standard),
    {{"A4", A4, 1}, {"E4", E4, 2}, {"C4", C4, 3}, {"G4", G4, 4}},
    4};

// BANJO
// 5 strings
const TUNING Banjo5Standard = {
    L10N_REF(Standard),
    {{"D4", D4, 1},
     {"B3", B3, 2},
     {"G3", G3, 3},
     {"D3", D3, 4},
     {"G4", G4, 5}},
    5};

// CIGAR BOX
// 3 strings
const TUNING CigarBox3OpenG = {
    L10N_REF(OpenG),
    {{"G3", G3, 1}, {"D3", D3, 2}, {"G2", G2, 3}},
    3};

const TUNING CigarBox3OpenD = {
    L10N_REF(OpenD),
    {{"Fs4", Fs4, 1}, {"A3", A3, 2}, {"D3", D3, 3}},
    3};

const TUNING CigarBox3OpenA = {
    L10N_REF(OpenA),
    {{"A4", A4, 1}, {"E4", E4, 2}, {"A3", A3, 3}},
    3};

// 4 strings
const TUNING CigarBox4OpenG = {
    L10N_REF(OpenG),
    {{"D4", D4, 1}, {"B3", B3, 2}, {"G3", G3, 3}, {"D3", D3, 4}},
    4};

// MISCELLANEOUS
// Fork Tunings
const TUNING ForkCommon = {L10N_REF(Common), {{"A4", 440.00f, 0}}, 1};
const TUNING ForkSarti = {L10N_REF(Sarti), {{"A4", 436.00f, 0}}, 1};
const TUNING ForkMid19Century = {L10N_REF(Fork1858), {{"A4", 435.00f, 0}}, 1};
const TUNING Fork18Century = {L10N_REF(Fork1750), {{"A4", 423.50f, 0}}, 1};
const TUNING ForkVerdi = {L10N_REF(Verdi), {{"C4", 256.00f, 0}}, 1};

// Other Tunings
const TUNING ScientificPitch = {
    L10N_REF(ScientificPitch),
    {{"C0", 16.0f, 0},
     {"C1", 32.0f, 0},
     {"C2", 64.0f, 0},
     {"C3", 128.0f, 0},
     {"C4", 256.0f, 0},
     {"C5", 512.0f, 0},
     {"C6", 1024.0f, 0},
     {"C7", 2048.0f, 0},
     {"C8", 4096.0f, 0},
     {"C9", 8192.0f, 0},
     {"C10", 16384.0f, 0},
     {"C11", 32768.0f, 0}},
    12};

#endif //TUNINGS_H
