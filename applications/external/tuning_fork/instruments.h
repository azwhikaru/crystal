#include "tunings.h"

const TUNING Guitar6Tunings[] = {
    Guitar6Standard,
    Guitar6DropD,
    Guitar6DADGAD,
    Guitar6D,
    Guitar6CGCFGCSharp,
    Guitar6DropC,
    Guitar6CGCFGC};

const TUNING Guitar7Tunings[] = {Guitar7Standard, Guitar7DropA, Guitar7A};
const VARIATION GuitarVariations[] = {
    {L10N_REF(Strings6), Guitar6Tunings, 7},
    {L10N_REF(Strings7), Guitar7Tunings, 3}};

const TUNING Bass4Tunings[] =
    {Bass4Standard, Bass4Tenor, Bass4DropD, Bass4D, Bass4DropCSharp, Bass4DropC};
const TUNING Bass5Tunings[] = {Bass5Standard, Bass5Tenor, Bass5DropA};
const VARIATION BassVariations[] = {
    {L10N_REF(Strings4), Bass4Tunings, 6},
    {L10N_REF(Strings5), Bass5Tunings, 3}};

const TUNING Ukulele4Tunings[] = {Ukulele4Standard};
const VARIATION UkuleleVariations[] = {{L10N_REF(Strings4), Ukulele4Tunings, 1}};

const TUNING Banjo5Tunings[] = {Banjo5Standard};
const VARIATION BanjoVariations[] = {{L10N_REF(Strings5), Banjo5Tunings, 1}};

const TUNING CigarBox3Tunings[] = {CigarBox3OpenG, CigarBox3OpenD, CigarBox3OpenA};
const TUNING CigarBox4Tunings[] = {CigarBox4OpenG};
const VARIATION CigarBoxVariations[] = {
    {L10N_REF(Strings3), CigarBox3Tunings, 3},
    {L10N_REF(Strings4), CigarBox4Tunings, 1}};

const TUNING ForkTunings[] = {ForkCommon, ForkSarti, ForkMid19Century, Fork18Century, ForkVerdi};
const TUNING OtherTunings[] = {ScientificPitch};
const VARIATION MiscellaneousVariations[] = {
    {L10N_REF(Forks), ForkTunings, 5},
    {L10N_REF(Other), OtherTunings, 1}};

const INSTRUMENT Instruments[] = {
    {L10N_REF(Guitar), GuitarVariations, 2},
    {L10N_REF(Bass), BassVariations, 2},
    {L10N_REF(Ukulele), UkuleleVariations, 1},
    {L10N_REF(Banjo), BanjoVariations, 1},
    {L10N_REF(CigarBox), CigarBoxVariations, 2},
    {L10N_REF(Misc), MiscellaneousVariations, 2}};

#define INSTRUMENTS_COUNT 6
