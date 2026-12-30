// GTK 3.24.49 (LGPL-2.1+) behavior, independently implemented with ZX values.
// ziran/print owns document output, not GTK settings or page geometry.
// Dimensions are millimetres internally. GTK treats pixel units like points.
static double print_mm(double n, double unit) {
  return unit == 3 ? n : unit == 2 ? n * 25.4 : n * 25.4 / 72;
}

static double print_units(double mm, double unit) {
  return unit == 3 ? mm : unit == 2 ? mm / 25.4 : mm * 72 / 25.4;
}

static Value print_clone(Value s) {
  Value result = zx_object(), keys = zxv_property_keys(s);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    zx_set(result, k, zx_get(s, k));
  }
  return result;
}

static Value print_paper(Value name, Value display, Value ppd, double w, double h,
                         int custom, int ipp) {
  return zx_props("Name", name, "DisplayName", display, "PPDName", ppd, "Width", w,
                  "Height", h, "custom", custom, "ipp", ipp);
}

// Standard media facts in gtk_paper_size_get_paper_sizes(FALSE) order, C locale.
static Value print_media(int i) {
  if (i == 0) {
    return print_paper(zx("asme_f"), zx("asme_f"), zx(""), 711.20001220703125, 1016, 0,
                       0);
  }
  if (i == 1) {
    return print_paper(zx("iso_2a0"), zx("A0×2"), zx(""), 1189, 1682, 0, 0);
  }
  if (i == 2) {
    return print_paper(zx("iso_a0"), zx("A0"), zx("A0"), 841, 1189, 0, 0);
  }
  if (i == 3) {
    return print_paper(zx("iso_a0x3"), zx("A0×3"), zx(""), 1189, 2523, 0, 0);
  }
  if (i == 4) {
    return print_paper(zx("iso_a1"), zx("A1"), zx("A1"), 594, 841, 0, 0);
  }
  if (i == 5) {
    return print_paper(zx("iso_a10"), zx("A10"), zx("A10"), 26, 37, 0, 0);
  }
  if (i == 6) {
    return print_paper(zx("iso_a1x3"), zx("A1×3"), zx(""), 841, 1783, 0, 0);
  }
  if (i == 7) {
    return print_paper(zx("iso_a1x4"), zx("A1×4"), zx(""), 841, 2378, 0, 0);
  }
  if (i == 8) {
    return print_paper(zx("iso_a2"), zx("A2"), zx("A2"), 420, 594, 0, 0);
  }
  if (i == 9) {
    return print_paper(zx("iso_a2x3"), zx("A2×3"), zx(""), 594, 1261, 0, 0);
  }
  if (i == 10) {
    return print_paper(zx("iso_a2x4"), zx("A2×4"), zx(""), 594, 1682, 0, 0);
  }
  if (i == 11) {
    return print_paper(zx("iso_a2x5"), zx("A2×5"), zx(""), 594, 2102, 0, 0);
  }
  if (i == 12) {
    return print_paper(zx("iso_a3"), zx("A3"), zx("A3"), 297, 420, 0, 0);
  }
  if (i == 13) {
    return print_paper(zx("iso_a3-extra"), zx("A3 Extra"), zx("A3Extra"), 322, 445, 0,
                       0);
  }
  if (i == 14) {
    return print_paper(zx("iso_a3x3"), zx("A3×3"), zx(""), 420, 891, 0, 0);
  }
  if (i == 15) {
    return print_paper(zx("iso_a3x4"), zx("A3×4"), zx(""), 420, 1189, 0, 0);
  }
  if (i == 16) {
    return print_paper(zx("iso_a3x5"), zx("A3×5"), zx(""), 420, 1486, 0, 0);
  }
  if (i == 17) {
    return print_paper(zx("iso_a3x6"), zx("A3×6"), zx(""), 420, 1783, 0, 0);
  }
  if (i == 18) {
    return print_paper(zx("iso_a3x7"), zx("A3×7"), zx(""), 420, 2080, 0, 0);
  }
  if (i == 19) {
    return print_paper(zx("iso_a4"), zx("A4"), zx("A4"), 210, 297, 0, 0);
  }
  if (i == 20) {
    return print_paper(zx("iso_a4-extra"), zx("A4 Extra"), zx("A4Extra"), 235.5,
                       322.29998779296875, 0, 0);
  }
  if (i == 21) {
    return print_paper(zx("iso_a4-tab"), zx("A4 Tab"), zx("A4Tab"), 225, 297, 0, 0);
  }
  if (i == 22) {
    return print_paper(zx("iso_a4x3"), zx("A4×3"), zx(""), 297, 630, 0, 0);
  }
  if (i == 23) {
    return print_paper(zx("iso_a4x4"), zx("A4×4"), zx(""), 297, 841, 0, 0);
  }
  if (i == 24) {
    return print_paper(zx("iso_a4x5"), zx("A4×5"), zx(""), 297, 1051, 0, 0);
  }
  if (i == 25) {
    return print_paper(zx("iso_a4x6"), zx("A4×6"), zx(""), 297, 1261, 0, 0);
  }
  if (i == 26) {
    return print_paper(zx("iso_a4x7"), zx("A4×7"), zx(""), 297, 1471, 0, 0);
  }
  if (i == 27) {
    return print_paper(zx("iso_a4x8"), zx("A4×8"), zx(""), 297, 1682, 0, 0);
  }
  if (i == 28) {
    return print_paper(zx("iso_a4x9"), zx("A4×9"), zx(""), 297, 1892, 0, 0);
  }
  if (i == 29) {
    return print_paper(zx("iso_a5"), zx("A5"), zx("A5"), 148, 210, 0, 0);
  }
  if (i == 30) {
    return print_paper(zx("iso_a5-extra"), zx("A5 Extra"), zx("A5Extra"), 174, 235, 0,
                       0);
  }
  if (i == 31) {
    return print_paper(zx("iso_a6"), zx("A6"), zx("A6"), 105, 148, 0, 0);
  }
  if (i == 32) {
    return print_paper(zx("iso_a7"), zx("A7"), zx("A7"), 74, 105, 0, 0);
  }
  if (i == 33) {
    return print_paper(zx("iso_a8"), zx("A8"), zx("A8"), 52, 74, 0, 0);
  }
  if (i == 34) {
    return print_paper(zx("iso_a9"), zx("A9"), zx("A9"), 37, 52, 0, 0);
  }
  if (i == 35) {
    return print_paper(zx("iso_b0"), zx("B0"), zx("ISOB0"), 1000, 1414, 0, 0);
  }
  if (i == 36) {
    return print_paper(zx("iso_b1"), zx("B1"), zx("ISOB1"), 707, 1000, 0, 0);
  }
  if (i == 37) {
    return print_paper(zx("iso_b10"), zx("B10"), zx("ISOB10"), 31, 44, 0, 0);
  }
  if (i == 38) {
    return print_paper(zx("iso_b2"), zx("B2"), zx("ISOB2"), 500, 707, 0, 0);
  }
  if (i == 39) {
    return print_paper(zx("iso_b3"), zx("B3"), zx("ISOB3"), 353, 500, 0, 0);
  }
  if (i == 40) {
    return print_paper(zx("iso_b4"), zx("B4"), zx("ISOB4"), 250, 353, 0, 0);
  }
  if (i == 41) {
    return print_paper(zx("iso_b5"), zx("B5"), zx("ISOB5"), 176, 250, 0, 0);
  }
  if (i == 42) {
    return print_paper(zx("iso_b5-extra"), zx("B5 Extra"), zx("ISOB5Extra"), 201, 276,
                       0, 0);
  }
  if (i == 43) {
    return print_paper(zx("iso_b6"), zx("B6"), zx("ISOB6"), 125, 176, 0, 0);
  }
  if (i == 44) {
    return print_paper(zx("iso_b6c4"), zx("B6/C4"), zx(""), 125, 324, 0, 0);
  }
  if (i == 45) {
    return print_paper(zx("iso_b7"), zx("B7"), zx("ISOB7"), 88, 125, 0, 0);
  }
  if (i == 46) {
    return print_paper(zx("iso_b8"), zx("B8"), zx("ISOB8"), 62, 88, 0, 0);
  }
  if (i == 47) {
    return print_paper(zx("iso_b9"), zx("B9"), zx("ISOB9"), 44, 62, 0, 0);
  }
  if (i == 48) {
    return print_paper(zx("iso_c0"), zx("C0"), zx("EnvC0"), 917, 1297, 0, 0);
  }
  if (i == 49) {
    return print_paper(zx("iso_c1"), zx("C1"), zx("EnvC1"), 648, 917, 0, 0);
  }
  if (i == 50) {
    return print_paper(zx("iso_c10"), zx("C10"), zx("EnvC10"), 28, 40, 0, 0);
  }
  if (i == 51) {
    return print_paper(zx("iso_c2"), zx("C2"), zx("EnvC2"), 458, 648, 0, 0);
  }
  if (i == 52) {
    return print_paper(zx("iso_c3"), zx("C3"), zx("EnvC3"), 324, 458, 0, 0);
  }
  if (i == 53) {
    return print_paper(zx("iso_c4"), zx("C4"), zx("EnvC4"), 229, 324, 0, 0);
  }
  if (i == 54) {
    return print_paper(zx("iso_c5"), zx("C5"), zx("EnvC5"), 162, 229, 0, 0);
  }
  if (i == 55) {
    return print_paper(zx("iso_c6"), zx("C6"), zx("EnvC6"), 114, 162, 0, 0);
  }
  if (i == 56) {
    return print_paper(zx("iso_c6c5"), zx("C6/C5"), zx("EnvC65"), 114, 229, 0, 0);
  }
  if (i == 57) {
    return print_paper(zx("iso_c7"), zx("C7"), zx("EnvC7"), 81, 114, 0, 0);
  }
  if (i == 58) {
    return print_paper(zx("iso_c7c6"), zx("C7/C6"), zx(""), 81, 162, 0, 0);
  }
  if (i == 59) {
    return print_paper(zx("iso_c8"), zx("C8"), zx("EnvC8"), 57, 81, 0, 0);
  }
  if (i == 60) {
    return print_paper(zx("iso_c9"), zx("C9"), zx("EnvC9"), 40, 57, 0, 0);
  }
  if (i == 61) {
    return print_paper(zx("iso_dl"), zx("DL Envelope"), zx("EnvDL"), 110, 220, 0, 0);
  }
  if (i == 62) {
    return print_paper(zx("iso_ra0"), zx("RA0"), zx(""), 860, 1220, 0, 0);
  }
  if (i == 63) {
    return print_paper(zx("iso_ra1"), zx("RA1"), zx(""), 610, 860, 0, 0);
  }
  if (i == 64) {
    return print_paper(zx("iso_ra2"), zx("RA2"), zx(""), 430, 610, 0, 0);
  }
  if (i == 65) {
    return print_paper(zx("iso_ra3"), zx("RA3"), zx(""), 305, 430, 0, 0);
  }
  if (i == 66) {
    return print_paper(zx("iso_ra4"), zx("RA4"), zx(""), 215, 305, 0, 0);
  }
  if (i == 67) {
    return print_paper(zx("iso_sra0"), zx("SRA0"), zx(""), 900, 1280, 0, 0);
  }
  if (i == 68) {
    return print_paper(zx("iso_sra1"), zx("SRA1"), zx(""), 640, 900, 0, 0);
  }
  if (i == 69) {
    return print_paper(zx("iso_sra2"), zx("SRA2"), zx(""), 450, 640, 0, 0);
  }
  if (i == 70) {
    return print_paper(zx("iso_sra3"), zx("SRA3"), zx(""), 320, 450, 0, 0);
  }
  if (i == 71) {
    return print_paper(zx("iso_sra4"), zx("SRA4"), zx(""), 225, 320, 0, 0);
  }
  if (i == 72) {
    return print_paper(zx("jis_b0"), zx("JB0"), zx("B0"), 1030, 1456, 0, 0);
  }
  if (i == 73) {
    return print_paper(zx("jis_b1"), zx("JB1"), zx("B1"), 728, 1030, 0, 0);
  }
  if (i == 74) {
    return print_paper(zx("jis_b10"), zx("JB10"), zx("B10"), 32, 45, 0, 0);
  }
  if (i == 75) {
    return print_paper(zx("jis_b2"), zx("JB2"), zx("B2"), 515, 728, 0, 0);
  }
  if (i == 76) {
    return print_paper(zx("jis_b3"), zx("JB3"), zx("B3"), 364, 515, 0, 0);
  }
  if (i == 77) {
    return print_paper(zx("jis_b4"), zx("JB4"), zx("B4"), 257, 364, 0, 0);
  }
  if (i == 78) {
    return print_paper(zx("jis_b5"), zx("JB5"), zx("B5"), 182, 257, 0, 0);
  }
  if (i == 79) {
    return print_paper(zx("jis_b6"), zx("JB6"), zx("B6"), 128, 182, 0, 0);
  }
  if (i == 80) {
    return print_paper(zx("jis_b7"), zx("JB7"), zx("B7"), 91, 128, 0, 0);
  }
  if (i == 81) {
    return print_paper(zx("jis_b8"), zx("JB8"), zx("B8"), 64, 91, 0, 0);
  }
  if (i == 82) {
    return print_paper(zx("jis_b9"), zx("JB9"), zx("B9"), 45, 64, 0, 0);
  }
  if (i == 83) {
    return print_paper(zx("jis_exec"), zx("jis exec"), zx(""), 216, 330, 0, 0);
  }
  if (i == 84) {
    return print_paper(zx("jpn_chou2"), zx("Choukei 2 Envelope"), zx(""),
                       111.09999847412109, 146, 0, 0);
  }
  if (i == 85) {
    return print_paper(zx("jpn_chou3"), zx("Choukei 3 Envelope"), zx("EnvChou3"), 120,
                       235, 0, 0);
  }
  if (i == 86) {
    return print_paper(zx("jpn_chou4"), zx("Choukei 4 Envelope"), zx("EnvChou4"), 90,
                       205, 0, 0);
  }
  if (i == 87) {
    return print_paper(zx("jpn_chou40"), zx("Choukei 40 Envelope"), zx("EnvChou40"), 90,
                       225, 0, 0);
  }
  if (i == 88) {
    return print_paper(zx("jpn_hagaki"), zx("hagaki (postcard)"), zx("Postcard"), 100,
                       148, 0, 0);
  }
  if (i == 89) {
    return print_paper(zx("jpn_kahu"), zx("kahu Envelope"), zx(""), 240,
                       322.10000610351562, 0, 0);
  }
  if (i == 90) {
    return print_paper(zx("jpn_kaku2"), zx("kaku2 Envelope"), zx("EnvKaku2"), 240, 332,
                       0, 0);
  }
  if (i == 91) {
    return print_paper(zx("jpn_kaku3"), zx("kaku3 Envelope"), zx("EnvKaku3"), 216, 277,
                       0, 0);
  }
  if (i == 92) {
    return print_paper(zx("jpn_kaku4"), zx("kaku4 Envelope"), zx("EnvKaku4"), 197, 267,
                       0, 0);
  }
  if (i == 93) {
    return print_paper(zx("jpn_kaku5"), zx("kaku5 Envelope"), zx("EnvKaku5"), 190, 240,
                       0, 0);
  }
  if (i == 94) {
    return print_paper(zx("jpn_kaku7"), zx("kaku7 Envelope"), zx("EnvKaku7"), 142, 205,
                       0, 0);
  }
  if (i == 95) {
    return print_paper(zx("jpn_kaku8"), zx("kaku8 Envelope"), zx("EnvKaku8"), 119, 197,
                       0, 0);
  }
  if (i == 96) {
    return print_paper(zx("jpn_oufuku"), zx("oufuku (reply postcard)"),
                       zx("DoublePostcard"), 148, 200, 0, 0);
  }
  if (i == 97) {
    return print_paper(zx("jpn_you4"), zx("you4 Envelope"), zx("EnvYou4"), 105, 235, 0,
                       0);
  }
  if (i == 98) {
    return print_paper(zx("jpn_you6"), zx("you6 Envelope"), zx("EnvYou6"), 98, 190, 0,
                       0);
  }
  if (i == 99) {
    return print_paper(zx("na_10x11"), zx("10×11"), zx("10x11"), 254,
                       279.39999389648438, 0, 0);
  }
  if (i == 100) {
    return print_paper(zx("na_10x13"), zx("10×13"), zx("10x13"), 254,
                       330.20001220703125, 0, 0);
  }
  if (i == 101) {
    return print_paper(zx("na_10x14"), zx("10×14"), zx("10x14"), 254,
                       355.60000610351562, 0, 0);
  }
  if (i == 102) {
    return print_paper(zx("na_10x15"), zx("10×15"), zx("10x15"), 254, 381, 0, 0);
  }
  if (i == 103) {
    return print_paper(zx("na_11x12"), zx("11×12"), zx("12x11"), 279.39999389648438,
                       304.79998779296875, 0, 0);
  }
  if (i == 104) {
    return print_paper(zx("na_11x15"), zx("11×15"), zx("15x11"), 279.39999389648438,
                       381, 0, 0);
  }
  if (i == 105) {
    return print_paper(zx("na_12x19"), zx("12×19"), zx("12x19"), 304.79998779296875,
                       482.60000610351562, 0, 0);
  }
  if (i == 106) {
    return print_paper(zx("na_5x7"), zx("5×7"), zx("5x7"), 127, 177.80000305175781, 0,
                       0);
  }
  if (i == 107) {
    return print_paper(zx("na_6x9"), zx("6×9 Envelope"), zx("6x9"), 152.39999389648438,
                       228.60000610351562, 0, 0);
  }
  if (i == 108) {
    return print_paper(zx("na_7x9"), zx("7×9 Envelope"), zx("7x9"), 177.80000305175781,
                       228.60000610351562, 0, 0);
  }
  if (i == 109) {
    return print_paper(zx("na_8x10"), zx("8×10 Envelope"), zx("8x10"),
                       203.19999694824219, 254, 0, 0);
  }
  if (i == 110) {
    return print_paper(zx("na_9x11"), zx("9×11 Envelope"), zx("9x11"),
                       228.60000610351562, 279.39999389648438, 0, 0);
  }
  if (i == 111) {
    return print_paper(zx("na_9x12"), zx("9×12 Envelope"), zx("9x12"),
                       228.60000610351562, 304.79998779296875, 0, 0);
  }
  if (i == 112) {
    return print_paper(zx("na_a2"), zx("a2 Envelope"), zx("EnvA2"), 111.125,
                       146.05000305175781, 0, 0);
  }
  if (i == 113) {
    return print_paper(zx("na_arch-a"), zx("Arch A"), zx("ARCHA"), 228.60000610351562,
                       304.79998779296875, 0, 0);
  }
  if (i == 114) {
    return print_paper(zx("na_arch-b"), zx("Arch B"), zx("ARCHB"), 304.79998779296875,
                       457.20001220703125, 0, 0);
  }
  if (i == 115) {
    return print_paper(zx("na_arch-c"), zx("Arch C"), zx("ARCHC"), 457.20001220703125,
                       609.5999755859375, 0, 0);
  }
  if (i == 116) {
    return print_paper(zx("na_arch-d"), zx("Arch D"), zx("ARCHD"), 609.5999755859375,
                       914.4000244140625, 0, 0);
  }
  if (i == 117) {
    return print_paper(zx("na_arch-e"), zx("Arch E"), zx("ARCHE"), 914.4000244140625,
                       1219.199951171875, 0, 0);
  }
  if (i == 118) {
    return print_paper(zx("na_b-plus"), zx("b-plus"), zx("SuperB"), 304.79998779296875,
                       486.91799926757812, 0, 0);
  }
  if (i == 119) {
    return print_paper(zx("na_c"), zx("c"), zx("AnsiC"), 431.79998779296875,
                       558.79998779296875, 0, 0);
  }
  if (i == 120) {
    return print_paper(zx("na_c5"), zx("c5 Envelope"), zx("6.5x9.5"),
                       165.10000610351562, 241.30000305175781, 0, 0);
  }
  if (i == 121) {
    return print_paper(zx("na_d"), zx("d"), zx("AnsiD"), 558.79998779296875,
                       863.5999755859375, 0, 0);
  }
  if (i == 122) {
    return print_paper(zx("na_e"), zx("e"), zx("AnsiE"), 863.5999755859375,
                       1117.5999755859375, 0, 0);
  }
  if (i == 123) {
    return print_paper(zx("na_edp"), zx("edp"), zx("11x14"), 279.39999389648438,
                       355.60000610351562, 0, 0);
  }
  if (i == 124) {
    return print_paper(zx("na_eur-edp"), zx("European edp"), zx(""), 304.79998779296875,
                       355.60000610351562, 0, 0);
  }
  if (i == 125) {
    return print_paper(zx("na_executive"), zx("Executive"), zx("Executive"),
                       184.14999389648438, 266.70001220703125, 0, 0);
  }
  if (i == 126) {
    return print_paper(zx("na_f"), zx("f"), zx("AnsiF"), 1117.5999755859375,
                       1727.199951171875, 0, 0);
  }
  if (i == 127) {
    return print_paper(zx("na_fanfold-eur"), zx("Fan-Fold European"),
                       zx("FanFoldGerman"), 215.89999389648438, 304.79998779296875, 0,
                       0);
  }
  if (i == 128) {
    return print_paper(zx("na_fanfold-us"), zx("Fan-Fold US"), zx("FanFoldUS"),
                       279.39999389648438, 377.82501220703125, 0, 0);
  }
  if (i == 129) {
    return print_paper(zx("na_foolscap"), zx("Fan-Fold German Legal"),
                       zx("FanFoldGermanLegal"), 215.89999389648438, 330.20001220703125,
                       0, 0);
  }
  if (i == 130) {
    return print_paper(zx("na_govt-legal"), zx("Government Legal"), zx("8x13"),
                       203.19999694824219, 330.20001220703125, 0, 0);
  }
  if (i == 131) {
    return print_paper(zx("na_govt-letter"), zx("Government Letter"), zx("8x10"),
                       203.19999694824219, 254, 0, 0);
  }
  if (i == 132) {
    return print_paper(zx("na_index-3x5"), zx("Index 3×5"), zx("3x5"),
                       76.199996948242188, 127, 0, 0);
  }
  if (i == 133) {
    return print_paper(zx("na_index-4x6"), zx("Index 4×6 (postcard)"), zx("4x6"),
                       101.59999847412109, 152.39999389648438, 0, 0);
  }
  if (i == 134) {
    return print_paper(zx("na_index-4x6-ext"), zx("Index 4×6 ext"), zx(""),
                       152.39999389648438, 203.19999694824219, 0, 0);
  }
  if (i == 135) {
    return print_paper(zx("na_index-5x8"), zx("Index 5×8"), zx("5x8"), 127,
                       203.19999694824219, 0, 0);
  }
  if (i == 136) {
    return print_paper(zx("na_invoice"), zx("Invoice"), zx("Statement"),
                       139.69999694824219, 215.89999389648438, 0, 0);
  }
  if (i == 137) {
    return print_paper(zx("na_ledger"), zx("Tabloid"), zx("Ledger"), 279.39999389648438,
                       431.79998779296875, 0, 0);
  }
  if (i == 138) {
    return print_paper(zx("na_legal"), zx("US Legal"), zx("Legal"), 215.89999389648438,
                       355.60000610351562, 0, 0);
  }
  if (i == 139) {
    return print_paper(zx("na_legal-extra"), zx("US Legal Extra"), zx("LegalExtra"),
                       241.30000305175781, 381, 0, 0);
  }
  if (i == 140) {
    return print_paper(zx("na_letter"), zx("US Letter"), zx("Letter"),
                       215.89999389648438, 279.39999389648438, 0, 0);
  }
  if (i == 141) {
    return print_paper(zx("na_letter-extra"), zx("US Letter Extra"), zx("LetterExtra"),
                       241.30000305175781, 304.79998779296875, 0, 0);
  }
  if (i == 142) {
    return print_paper(zx("na_letter-plus"), zx("US Letter Plus"), zx("LetterPlus"),
                       215.89999389648438, 322.32598876953125, 0, 0);
  }
  if (i == 143) {
    return print_paper(zx("na_monarch"), zx("Monarch Envelope"), zx("EnvMonarch"),
                       98.425003051757812, 190.5, 0, 0);
  }
  if (i == 144) {
    return print_paper(zx("na_number-10"), zx("#10 Envelope"), zx("Env10"),
                       104.77500152587891, 241.30000305175781, 0, 0);
  }
  if (i == 145) {
    return print_paper(zx("na_number-11"), zx("#11 Envelope"), zx("Env11"),
                       114.30000305175781, 263.52499389648438, 0, 0);
  }
  if (i == 146) {
    return print_paper(zx("na_number-12"), zx("#12 Envelope"), zx("Env12"),
                       120.65000152587891, 279.39999389648438, 0, 0);
  }
  if (i == 147) {
    return print_paper(zx("na_number-14"), zx("#14 Envelope"), zx("Env14"), 127,
                       292.10000610351562, 0, 0);
  }
  if (i == 148) {
    return print_paper(zx("na_number-9"), zx("#9 Envelope"), zx("Env9"),
                       98.425003051757812, 225.42500305175781, 0, 0);
  }
  if (i == 149) {
    return print_paper(zx("na_oficio"), zx("Oficio"), zx("Oficio"), 215.89999389648438,
                       340.3599853515625, 0, 0);
  }
  if (i == 150) {
    return print_paper(zx("na_personal"), zx("Personal Envelope"), zx("EnvPersonal"),
                       92.074996948242188, 165.10000610351562, 0, 0);
  }
  if (i == 151) {
    return print_paper(zx("na_quarto"), zx("Quarto"), zx("Quarto"), 215.89999389648438,
                       275.08200073242188, 0, 0);
  }
  if (i == 152) {
    return print_paper(zx("na_super-a"), zx("Super A"), zx("SuperA"),
                       227.07600402832031, 355.60000610351562, 0, 0);
  }
  if (i == 153) {
    return print_paper(zx("na_super-b"), zx("Super B"), zx("SuperB"),
                       330.20001220703125, 482.60000610351562, 0, 0);
  }
  if (i == 154) {
    return print_paper(zx("na_wide-format"), zx("Wide Format"), zx(""), 762,
                       1066.800048828125, 0, 0);
  }
  if (i == 155) {
    return print_paper(zx("oe_photo-l"), zx("Photo L"), zx("3.5x5"), 88.900001525878906,
                       127, 0, 0);
  }
  if (i == 156) {
    return print_paper(zx("om_dai-pa-kai"), zx("Dai-pa-kai"), zx(""), 275, 395, 0, 0);
  }
  if (i == 157) {
    return print_paper(zx("om_folio"), zx("Folio"), zx("Folio"), 210, 330, 0, 0);
  }
  if (i == 158) {
    return print_paper(zx("om_folio-sp"), zx("Folio sp"), zx("FolioSP"), 215, 315, 0,
                       0);
  }
  if (i == 159) {
    return print_paper(zx("om_invite"), zx("Invite Envelope"), zx("EnvInvite"), 220,
                       220, 0, 0);
  }
  if (i == 160) {
    return print_paper(zx("om_italian"), zx("Italian Envelope"), zx("EnvItalian"), 110,
                       230, 0, 0);
  }
  if (i == 161) {
    return print_paper(zx("om_juuro-ku-kai"), zx("juuro-ku-kai"), zx(""), 198, 275, 0,
                       0);
  }
  if (i == 162) {
    return print_paper(zx("om_large-photo"), zx("Large Photo"), zx("om_large-photo"),
                       200, 300, 0, 0);
  }
  if (i == 163) {
    return print_paper(zx("om_medium-photo"), zx("Medium Photo"), zx(""), 130, 180, 0,
                       0);
  }
  if (i == 164) {
    return print_paper(zx("om_pa-kai"), zx("pa-kai"), zx(""), 267, 389, 0, 0);
  }
  if (i == 165) {
    return print_paper(zx("om_postfix"), zx("Postfix Envelope"), zx(""), 114, 229, 0,
                       0);
  }
  if (i == 166) {
    return print_paper(zx("om_small-photo"), zx("Small Photo"), zx("om_small-photo"),
                       100, 150, 0, 0);
  }
  if (i == 167) {
    return print_paper(zx("om_wide-photo"), zx("Wide Photo"), zx("om_wide-photo"), 100,
                       200, 0, 0);
  }
  if (i == 168) {
    return print_paper(zx("prc_1"), zx("prc1 Envelope"), zx("EnvPRC1"), 102, 165, 0, 0);
  }
  if (i == 169) {
    return print_paper(zx("prc_10"), zx("prc10 Envelope"), zx("EnvPRC10"), 324, 458, 0,
                       0);
  }
  if (i == 170) {
    return print_paper(zx("prc_16k"), zx("prc 16k"), zx("PRC16K"), 146, 215, 0, 0);
  }
  if (i == 171) {
    return print_paper(zx("prc_2"), zx("prc2 Envelope"), zx("EnvPRC2"), 102, 176, 0, 0);
  }
  if (i == 172) {
    return print_paper(zx("prc_3"), zx("prc3 Envelope"), zx("EnvPRC3"), 125, 176, 0, 0);
  }
  if (i == 173) {
    return print_paper(zx("prc_32k"), zx("prc 32k"), zx("PRC32K"), 97, 151, 0, 0);
  }
  if (i == 174) {
    return print_paper(zx("prc_4"), zx("prc4 Envelope"), zx("EnvPRC4"), 110, 208, 0, 0);
  }
  if (i == 175) {
    return print_paper(zx("prc_5"), zx("prc5 Envelope"), zx("EnvPRC5"), 110, 220, 0, 0);
  }
  if (i == 176) {
    return print_paper(zx("prc_6"), zx("prc6 Envelope"), zx("EnvPRC6"), 120, 230, 0, 0);
  }
  if (i == 177) {
    return print_paper(zx("prc_7"), zx("prc7 Envelope"), zx("EnvPRC7"), 160, 230, 0, 0);
  }
  if (i == 178) {
    return print_paper(zx("prc_8"), zx("prc8 Envelope"), zx("EnvPRC8"), 120, 309, 0, 0);
  }
  if (i == 179) {
    return print_paper(zx("prc_9"), zx("prc9 Envelope"), zx("EnvPRC9"), 229, 324, 0, 0);
  }
  if (i == 180) {
    return print_paper(zx("roc_16k"), zx("ROC 16k"), zx("roc16k"), 196.85000610351562,
                       273.04998779296875, 0, 0);
  }
  if (i == 181) {
    return print_paper(zx("roc_8k"), zx("ROC 8k"), zx("roc8k"), 273.04998779296875,
                       393.70001220703125, 0, 0);
  }
  return zx_null();
}

static Value api_paper_size_get_paper_sizes(double include_custom) {
  Value a = zx_array();
  for (int i = 0;; i++) {
    Value p = print_media(i);
    if (!zxv_truth(p)) {
      return a;
    }
    zxv_append(a, p);
  }
}

static Value api_paper_size_get_default(void) {
  Value locale = zxv_host_locale();
  Value region = zxv_units(locale, 3, 2);
  return zxv_index(zx_list("US", "CA", "MX", "PH", "CL", "CO", "CR", "GT", "NI", "PA",
                           "PR", "SV", "VE", "BZ"),
                   region, 0) >= 0
             ? zx("na_letter")
             : zx("iso_a4");
}

static Value api_paper_size_new_custom(Value name, Value display, double w, double h,
                                       double unit) {
  return print_paper(name, zxv_is_string(display) ? display : name, zx_null(),
                     print_mm(w, unit), print_mm(h, unit), 1, 0);
}

static Value api_paper_size_new(Value name) {
  if (!zxv_is_string(name)) {
    name = api_paper_size_get_default();
  }
  Value base = name;
  int pos = zx_number(zx_method(name, "lastIndexOf", "_")), len = zxv_length(name);
  Value suffix = zxv_units(name, len - 2, 2);
  double w = 0, h = 0;
  if (pos > 0 && (zx_equal(suffix, zx("mm")) || zx_equal(suffix, zx("in")))) {
    Value dims = zx_method(zxv_units(name, pos + 1, len - pos - 3), "split", "x");
    if (zxv_length(dims) == 2) {
      int u = zx_equal(suffix, zx("mm")) ? 3 : 2;
      w = print_mm(zx_number(zx_get(dims, 0)), u);
      h = print_mm(zx_number(zx_get(dims, 1)), u);
      if (w > 0 && h > 0) {
        base = zxv_units(name, 0, pos);
      }
    }
  }
  for (int i = 0;; i++) {
    Value p = print_media(i);
    if (!zxv_truth(p)) {
      break;
    }
    if (zx_equal(zx_get(p, "Name"), base)) {
      return p;
    }
  }
  if (!zx_equal(base, name)) {
    return api_paper_size_new_custom(base, base, w, h, 3);
  }
  return print_paper(name, name, zx_null(), 210, 297, 0, 0);
}

static Value api_paper_size_new_from_ppd(Value ppd, Value display, double w, double h) {
  int n = zxv_length(ppd);
  Value key = ppd;
  if (n > 11 && zx_equal(zxv_units(ppd, n - 11, 11), zx(".Transverse"))) {
    key = zxv_units(ppd, 0, n - 11);
  }
  for (int i = 0;; i++) {
    Value p = print_media(i);
    if (!zxv_truth(p)) {
      break;
    }
    if (zx_equal(zx_get(p, "PPDName"), key)) {
      zx_set(p, "PPDName", ppd);
      return p;
    }
  }
  return print_paper(zx_join("ppd_", ppd), display, ppd, print_mm(w, 1), print_mm(h, 1),
                     1, 0);
}

static Value api_paper_size_new_from_ipp(Value name, double w, double h) {
  Value p = api_paper_size_new_custom(name, name, w, h, 1);
  for (int i = 0;; i++) {
    Value a = print_media(i);
    if (!zxv_truth(a)) {
      break;
    }
    double x = print_units(zx_number(zx_get(a, "Width")), 1) - w,
           y = print_units(zx_number(zx_get(a, "Height")), 1) - h;
    if (zx_equal(name, zx_get(a, "Name")) || (x > -5 && x < 5 && y > -5 && y < 5)) {
      zx_set(p, "DisplayName", zx_get(a, "DisplayName"));
      zx_set(p, "custom", 0);
      zx_set(p, "ipp", 1);
      break;
    }
  }
  return p;
}

static Value api_paper_size_copy(Value p) {
  return print_clone(p);
}

static double api_paper_size_is_equal(Value a, Value b) {
  return zx_equal(zx_get(a, "Name"), zx_get(b, "Name"));
}

static void api_paper_size_set_size(Value p, double w, double h, double unit) {
  if (zxv_truth(zx_get(p, "custom"))) {
    zx_set(p, "Width", print_mm(w, unit));
    zx_set(p, "Height", print_mm(h, unit));
  }
}

static Value api_paper_size_to_gvariant(Value p) {
  Value d = zx_props("DisplayName", zx_get(p, "DisplayName"), "Width",
                     zx_get(p, "Width"), "Height", zx_get(p, "Height"));
  Value k = zxv_is_string(zx_get(p, "PPDName")) ? zx("PPDName") : zx("Name");
  zx_set(d, k, zx_get(p, k));
  return d;
}

static Value api_paper_size_new_from_gvariant(Value d) {
  Value ppd = zx_get(d, "PPDName"), display = zx_get(d, "DisplayName"),
        name = zx_get(d, "Name");
  double w = zx_number(zx_get(d, "Width")), h = zx_number(zx_get(d, "Height"));
  if (!zxv_is_number(zx_get(d, "Width")) || !zxv_is_number(zx_get(d, "Height"))) {
    return zx_null();
  }
  if (zxv_is_string(ppd)) {
    return api_paper_size_new_from_ppd(ppd, display, print_units(w, 1),
                                       print_units(h, 1));
  }
  if (!zxv_is_string(name)) {
    return zx_null();
  }
  return api_paper_size_new_custom(name, display, w, h, 3);
}

static Value print_page_orientations(void) {
  return zx_list("portrait", "landscape", "reverse-portrait", "reverse-landscape");
}

static Value print_orientations(void) {
  return zx_list("portrait", "landscape", "reverse_portrait", "reverse_landscape");
}

static int print_enum(Value values, Value v, int fallback) {
  int i = zxv_index(values, v, 0);
  return i < 0 ? fallback : i;
}

static Value api_paper_size_get_name(Value p) {
  return zx_get(p, "Name");
}

static Value api_paper_size_get_display_name(Value p) {
  return zx_get(p, "DisplayName");
}

static Value api_paper_size_get_ppd_name(Value p) {
  return zx_get(p, "PPDName");
}

static double api_paper_size_is_custom(Value p) {
  return zx_number(zx_get(p, "custom"));
}

static double api_paper_size_is_ipp(Value p) {
  return zx_number(zx_get(p, "ipp"));
}

static double api_paper_size_get_width(Value p, double unit) {
  return print_units(zx_number(zx_get(p, "Width")), unit);
}

static double api_paper_size_get_height(Value p, double unit) {
  return print_units(zx_number(zx_get(p, "Height")), unit);
}

static double api_paper_size_get_default_top_margin(Value p, double unit) {
  return print_units(6.35, unit);
}

static double api_page_setup_get_top_margin(Value s, double unit) {
  return print_units(zx_number(zx_get(s, "MarginTop")), unit);
}

static void api_page_setup_set_top_margin(Value s, double n, double unit) {
  zx_set(s, "MarginTop", print_mm(n, unit));
}

static double api_paper_size_get_default_bottom_margin(Value p, double unit) {
  if (zxv_index(zx_list("iso_a4", "na_letter", "na_legal"), api_paper_size_get_name(p),
                0) >= 0) {
    return print_units(14.224, unit);
  }
  return print_units(6.35, unit);
}

static double api_page_setup_get_bottom_margin(Value s, double unit) {
  return print_units(zx_number(zx_get(s, "MarginBottom")), unit);
}

static void api_page_setup_set_bottom_margin(Value s, double n, double unit) {
  zx_set(s, "MarginBottom", print_mm(n, unit));
}

static double api_paper_size_get_default_left_margin(Value p, double unit) {
  return print_units(6.35, unit);
}

static double api_page_setup_get_left_margin(Value s, double unit) {
  return print_units(zx_number(zx_get(s, "MarginLeft")), unit);
}

static void api_page_setup_set_left_margin(Value s, double n, double unit) {
  zx_set(s, "MarginLeft", print_mm(n, unit));
}

static double api_paper_size_get_default_right_margin(Value p, double unit) {
  return print_units(6.35, unit);
}

static double api_page_setup_get_right_margin(Value s, double unit) {
  return print_units(zx_number(zx_get(s, "MarginRight")), unit);
}

static void api_page_setup_set_right_margin(Value s, double n, double unit) {
  zx_set(s, "MarginRight", print_mm(n, unit));
}

static void api_page_setup_set_paper_size(Value s, Value p) {
  zx_set(s, "paper", api_paper_size_copy(p));
}

static void api_page_setup_set_paper_size_and_default_margins(Value s, Value p) {
  api_page_setup_set_paper_size(s, p);
  api_page_setup_set_top_margin(s, api_paper_size_get_default_top_margin(p, 3), 3);
  api_page_setup_set_bottom_margin(s, api_paper_size_get_default_bottom_margin(p, 3),
                                   3);
  api_page_setup_set_left_margin(s, api_paper_size_get_default_left_margin(p, 3), 3);
  api_page_setup_set_right_margin(s, api_paper_size_get_default_right_margin(p, 3), 3);
}

static Value api_page_setup_new(void) {
  Value s = zx_props("Orientation", 0);
  api_page_setup_set_paper_size_and_default_margins(s, api_paper_size_new(zx_null()));
  return s;
}

static Value api_page_setup_get_paper_size(Value s) {
  return zx_get(s, "paper");
}

static Value api_page_setup_copy(Value s) {
  Value d = print_clone(s);
  api_page_setup_set_paper_size(d, api_page_setup_get_paper_size(s));
  return d;
}

static double api_page_setup_get_orientation(Value s) {
  return zx_number(zx_get(s, "Orientation"));
}

static void api_page_setup_set_orientation(Value s, double o) {
  zx_set(s, "Orientation", o);
}

static double print_extent(Value s, int height, int page, double unit) {
  Value p = api_page_setup_get_paper_size(s);
  int vertical = height ^ ((int)api_page_setup_get_orientation(s) & 1);
  double mm =
      vertical ? api_paper_size_get_height(p, 3) : api_paper_size_get_width(p, 3);
  if (page) {
    if (vertical) {
      mm -=
          api_page_setup_get_top_margin(s, 3) + api_page_setup_get_bottom_margin(s, 3);
    } else {
      mm -=
          api_page_setup_get_left_margin(s, 3) + api_page_setup_get_right_margin(s, 3);
    }
  }
  return print_units(mm, unit);
}

static double api_page_setup_get_paper_width(Value s, double unit) {
  return print_extent(s, 0, 0, unit);
}

static double api_page_setup_get_paper_height(Value s, double unit) {
  return print_extent(s, 1, 0, unit);
}

static double api_page_setup_get_page_width(Value s, double unit) {
  return print_extent(s, 0, 1, unit);
}

static double api_page_setup_get_page_height(Value s, double unit) {
  return print_extent(s, 1, 1, unit);
}

static Value print_margins(void) {
  return zx_list("MarginTop", "MarginBottom", "MarginLeft", "MarginRight");
}

static Value api_page_setup_to_gvariant(Value s) {
  Value d = api_paper_size_to_gvariant(api_page_setup_get_paper_size(s)),
        keys = print_margins();
  for (int i = 0; i < 4; i++) {
    Value k = zx_get(keys, i);
    zx_set(d, k, zx_get(s, k));
  }
  zx_set(d, "Orientation",
         zx_get(print_page_orientations(), api_page_setup_get_orientation(s)));
  return d;
}

static Value api_page_setup_new_from_gvariant(Value d) {
  Value p = api_paper_size_new_from_gvariant(d);
  if (!zxv_truth(p)) {
    return zx_null();
  }
  Value s = api_page_setup_new(), keys = print_margins();
  api_page_setup_set_paper_size(s, p);
  for (int i = 0; i < 4; i++) {
    Value k = zx_get(keys, i);
    if (zxv_is_number(zx_get(d, k))) {
      zx_set(s, k, zx_get(d, k));
    }
  }
  api_page_setup_set_orientation(
      s, print_enum(print_page_orientations(), zx_get(d, "Orientation"), 0));
  return s;
}

static Value api_print_settings_new(void) {
  Value s = zx_object();
  zxv_set_prototype(s, zx_null());
  return s;
}

static void api_print_settings_unset(Value s, Value k) {
  zxv_delete_property(s, k);
}

static void api_print_settings_set(Value s, Value k, Value v) {
  if (zxv_is_string(v)) {
    zx_set(s, k, v);
  } else {
    api_print_settings_unset(s, k);
  }
}

static Value api_print_settings_get(Value s, Value k) {
  Value v = zx_get(s, k);
  return zxv_is_string(v) ? v : zx_null();
}

static double api_print_settings_has_key(Value s, Value k) {
  return zxv_is_string(zx_get(s, k));
}

static Value api_print_settings_copy(Value s) {
  Value d = api_print_settings_new(), keys = zxv_property_keys(s);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    api_print_settings_set(d, k, zx_get(s, k));
  }
  return d;
}

static Value api_print_settings_to_gvariant(Value s) {
  return api_print_settings_copy(s);
}

static Value api_print_settings_new_from_gvariant(Value d) {
  return api_print_settings_copy(d);
}

static void api_print_settings_foreach(Value s, Value callback, Value data) {
  Value keys = zxv_property_keys(s);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    zx_call(callback, k, zx_get(s, k), data);
  }
}

static double api_print_settings_get_bool(Value s, Value k) {
  return zx_equal(zx_get(s, k), zx("true"));
}

static void api_print_settings_set_bool(Value s, Value k, double n) {
  zx_set(s, k, n ? zx("true") : zx("false"));
}

static double print_parse(Value text, int integer) {
  int i = 0, n = zxv_length(text);
  while (i < n && zxv_char_code(text, i) <= 32) {
    i++;
  }
  int start = i;
  int dot = 0, exp = 0;
  for (; i < n; i++) {
    int c = zxv_char_code(text, i);
    if (c >= 48 && c <= 57) {
      continue;
    }
    if ((c == 43 || c == 45) && i == start) {
      continue;
    }
    if (!integer && c == 46 && !dot && !exp) {
      dot = 1;
      continue;
    }
    if (!integer && (c == 69 || c == 101) && !exp) {
      exp = 1;
      if (i + 1 < n &&
          (zxv_char_code(text, i + 1) == 43 || zxv_char_code(text, i + 1) == 45)) {
        i++;
      }
      continue;
    }
    break;
  }
  double x = zx_number(zxv_units(text, start, i - start));
  return x == x ? x : 0;
}

static double api_print_settings_get_int_with_default(Value s, Value k, double d) {
  return api_print_settings_has_key(s, k) ? print_parse(zx_get(s, k), 1) : d;
}

static double api_print_settings_get_double_with_default(Value s, Value k, double d) {
  return api_print_settings_has_key(s, k) ? print_parse(zx_get(s, k), 0) : d;
}

static double api_print_settings_get_int(Value s, Value k) {
  return api_print_settings_get_int_with_default(s, k, 0);
}

static double api_print_settings_get_double(Value s, Value k) {
  return api_print_settings_get_double_with_default(s, k, 0);
}

static void api_print_settings_set_int(Value s, Value k, double x) {
  zx_set(s, k, zxv_to_string(zx((int)x)));
}

static void api_print_settings_set_double(Value s, Value k, double x) {
  Value text = zx_method(zx(x), "toPrecision", 17);
  int n = zxv_length(text);
  if (zx_number(zx_method(text, "indexOf", ".")) >= 0 &&
      zx_number(zx_method(text, "indexOf", "e")) < 0) {
    while (n > 0 && zxv_char_code(text, n - 1) == 48) {
      n--;
    }
    if (n > 0 && zxv_char_code(text, n - 1) == 46) {
      n--;
    }
  }
  zx_set(s, k, zxv_units(text, 0, n));
}

static void api_print_settings_set_length(Value s, Value k, double n, double unit) {
  api_print_settings_set_double(s, k, print_mm(n, unit));
}

static double api_print_settings_get_length(Value s, Value k, double unit) {
  return print_units(api_print_settings_get_double(s, k), unit);
}

static Value api_print_settings_get_printer(Value s) {
  return api_print_settings_get(s, zx("printer"));
}

static void api_print_settings_set_printer(Value s, Value v) {
  api_print_settings_set(s, zx("printer"), v);
}

static Value api_print_settings_get_default_source(Value s) {
  return api_print_settings_get(s, zx("default-source"));
}

static void api_print_settings_set_default_source(Value s, Value v) {
  api_print_settings_set(s, zx("default-source"), v);
}

static Value api_print_settings_get_media_type(Value s) {
  return api_print_settings_get(s, zx("media-type"));
}

static void api_print_settings_set_media_type(Value s, Value v) {
  api_print_settings_set(s, zx("media-type"), v);
}

static Value api_print_settings_get_dither(Value s) {
  return api_print_settings_get(s, zx("dither"));
}

static void api_print_settings_set_dither(Value s, Value v) {
  api_print_settings_set(s, zx("dither"), v);
}

static Value api_print_settings_get_finishings(Value s) {
  return api_print_settings_get(s, zx("finishings"));
}

static void api_print_settings_set_finishings(Value s, Value v) {
  api_print_settings_set(s, zx("finishings"), v);
}

static Value api_print_settings_get_output_bin(Value s) {
  return api_print_settings_get(s, zx("output-bin"));
}

static void api_print_settings_set_output_bin(Value s, Value v) {
  api_print_settings_set(s, zx("output-bin"), v);
}

static double api_print_settings_get_orientation(Value s) {
  return print_enum(print_orientations(), zx_get(s, "orientation"), 0);
}

static void api_print_settings_set_orientation(Value s, double n) {
  api_print_settings_set(s, zx("orientation"), zx_get(print_orientations(), n));
}

static Value print_duplex_names(void) {
  return zx_list("simplex", "horizontal", "vertical");
}

static double api_print_settings_get_duplex(Value s) {
  return print_enum(print_duplex_names(), zx_get(s, "duplex"), 0);
}

static void api_print_settings_set_duplex(Value s, double n) {
  api_print_settings_set(s, zx("duplex"), zx_get(print_duplex_names(), n));
}

static Value print_quality_names(void) {
  return zx_list("low", "normal", "high", "draft");
}

static double api_print_settings_get_quality(Value s) {
  return print_enum(print_quality_names(), zx_get(s, "quality"), 1);
}

static void api_print_settings_set_quality(Value s, double n) {
  api_print_settings_set(s, zx("quality"), zx_get(print_quality_names(), n));
}

static Value print_print_pages_names(void) {
  return zx_list("all", "current", "ranges", "selection");
}

static double api_print_settings_get_print_pages(Value s) {
  return print_enum(print_print_pages_names(), zx_get(s, "print-pages"), 0);
}

static void api_print_settings_set_print_pages(Value s, double n) {
  api_print_settings_set(s, zx("print-pages"), zx_get(print_print_pages_names(), n));
}

static Value print_page_set_names(void) {
  return zx_list("all", "even", "odd");
}

static double api_print_settings_get_page_set(Value s) {
  return print_enum(print_page_set_names(), zx_get(s, "page-set"), 0);
}

static void api_print_settings_set_page_set(Value s, double n) {
  api_print_settings_set(s, zx("page-set"), zx_get(print_page_set_names(), n));
}

static Value print_number_up_layout_names(void) {
  return zx_list("lrtb", "lrbt", "rltb", "rlbt", "tblr", "tbrl", "btlr", "btrl");
}

static double api_print_settings_get_number_up_layout(Value s) {
  return print_enum(print_number_up_layout_names(), zx_get(s, "number-up-layout"), 0);
}

static void api_print_settings_set_number_up_layout(Value s, double n) {
  api_print_settings_set(s, zx("number-up-layout"),
                         zx_get(print_number_up_layout_names(), n));
}

static double api_print_settings_get_collate(Value s) {
  return !api_print_settings_has_key(s, zx("collate")) ||
         api_print_settings_get_bool(s, zx("collate"));
}

static void api_print_settings_set_collate(Value s, double n) {
  api_print_settings_set_bool(s, zx("collate"), n);
}

static double api_print_settings_get_reverse(Value s) {
  return api_print_settings_get_bool(s, zx("reverse"));
}

static void api_print_settings_set_reverse(Value s, double n) {
  api_print_settings_set_bool(s, zx("reverse"), n);
}

static double api_print_settings_get_use_color(Value s) {
  return !api_print_settings_has_key(s, zx("use-color")) ||
         api_print_settings_get_bool(s, zx("use-color"));
}

static void api_print_settings_set_use_color(Value s, double n) {
  api_print_settings_set_bool(s, zx("use-color"), n);
}

static double api_print_settings_get_n_copies(Value s) {
  return api_print_settings_get_int_with_default(s, zx("n-copies"), 1);
}

static void api_print_settings_set_n_copies(Value s, double n) {
  api_print_settings_set_int(s, zx("n-copies"), n);
}

static double api_print_settings_get_number_up(Value s) {
  return api_print_settings_get_int_with_default(s, zx("number-up"), 1);
}

static void api_print_settings_set_number_up(Value s, double n) {
  api_print_settings_set_int(s, zx("number-up"), n);
}

static double api_print_settings_get_resolution(Value s) {
  return api_print_settings_get_int_with_default(s, zx("resolution"), 300);
}

static double api_print_settings_get_resolution_x(Value s) {
  return api_print_settings_get_int_with_default(s, zx("resolution-x"),
                                                 api_print_settings_get_resolution(s));
}

static double api_print_settings_get_resolution_y(Value s) {
  return api_print_settings_get_int_with_default(s, zx("resolution-y"),
                                                 api_print_settings_get_resolution(s));
}

static double api_print_settings_get_printer_lpi(Value s) {
  return api_print_settings_get_double_with_default(s, zx("printer-lpi"), 150);
}

static void api_print_settings_set_printer_lpi(Value s, double n) {
  api_print_settings_set_double(s, zx("printer-lpi"), n);
}

static double api_print_settings_get_scale(Value s) {
  return api_print_settings_get_double_with_default(s, zx("scale"), 100);
}

static void api_print_settings_set_scale(Value s, double n) {
  api_print_settings_set_double(s, zx("scale"), n);
}

static double api_print_settings_get_paper_width(Value s, double unit) {
  return api_print_settings_get_length(s, zx("paper-width"), unit);
}

static void api_print_settings_set_paper_width(Value s, double n, double unit) {
  api_print_settings_set_length(s, zx("paper-width"), n, unit);
}

static double api_print_settings_get_paper_height(Value s, double unit) {
  return api_print_settings_get_length(s, zx("paper-height"), unit);
}

static void api_print_settings_set_paper_height(Value s, double n, double unit) {
  api_print_settings_set_length(s, zx("paper-height"), n, unit);
}

static void api_print_settings_set_resolution_xy(Value s, double x, double y) {
  api_print_settings_set_int(s, zx("resolution"), x);
  api_print_settings_set_int(s, zx("resolution-x"), x);
  api_print_settings_set_int(s, zx("resolution-y"), y);
}

static void api_print_settings_set_resolution(Value s, double n) {
  api_print_settings_set_resolution_xy(s, n, n);
}

static void api_print_settings_set_paper_size(Value s, Value p) {
  if (!zxv_truth(p)) {
    api_print_settings_unset(s, zx("paper-format"));
    return;
  }
  Value name = api_paper_size_get_name(p);
  if (api_paper_size_is_custom(p)) {
    name = zx_join("custom-", name);
    api_print_settings_set_paper_width(s, api_paper_size_get_width(p, 3), 3);
    api_print_settings_set_paper_height(s, api_paper_size_get_height(p, 3), 3);
  }
  zx_set(s, "paper-format", name);
}

static Value api_print_settings_get_paper_size(Value s) {
  Value name = api_print_settings_get(s, zx("paper-format"));
  if (!zxv_is_string(name)) {
    return zx_null();
  }
  if (zx_equal(zxv_units(name, 0, 7), zx("custom-"))) {
    name = zxv_units(name, 7, zxv_length(name) - 7);
    return api_paper_size_new_custom(name, name,
                                     api_print_settings_get_paper_width(s, 3),
                                     api_print_settings_get_paper_height(s, 3), 3);
  }
  return api_paper_size_new(name);
}

static void api_print_settings_set_page_ranges(Value s, Value ranges, double count) {
  Value text = zx("");
  for (int i = 0; i < count && i < zxv_length(ranges); i++) {
    Value r = zx_get(ranges, i), a = zx_get(r, "start"), b = zx_get(r, "end");
    if (i) {
      text = zx_join(text, ",");
    }
    text = zx_join(text, zxv_to_string(a));
    if (!zx_equal(a, b)) {
      text = zx_join(text, "-", zxv_to_string(b));
    }
  }
  zx_set(s, "page-ranges", text);
}

static Value api_print_settings_get_page_ranges(Value s) {
  Value text = api_print_settings_get(s, zx("page-ranges")), ranges = zx_array();
  if (!zxv_truth(text)) {
    return ranges;
  }
  Value parts = zx_method(text, "split", ",");
  for (int i = 0; i < zxv_length(parts); i++) {
    Value pair = zx_method(zx_get(parts, i), "split", "-");
    double a = print_parse(zx_get(pair, 0), 1),
           b = zxv_length(pair) > 1 ? print_parse(zx_get(pair, 1), 1) : a;
    zxv_append(ranges, zx_props("start", a, "end", b));
  }
  return ranges;
}

// Key files are group dictionaries of decoded strings. Named streams use the
// image filesystem, with the same lifetime as other C99 files in the app.
#include <stdio.h>
#include <stdlib.h>

static void print_merge(Value dest, Value src) {
  Value keys = zxv_property_keys(src);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i), v = zx_get(src, k);
    if (zxv_is_number(v)) {
      api_print_settings_set_double(dest, k, zx_number(v));
    } else {
      zx_set(dest, k, v);
    }
  }
}

static Value print_group(Value file, Value name, int create) {
  if (!zxv_truth(file)) {
    return zx_null();
  }
  Value g = zx_get(file, name);
  if (!zxv_truth(g) && create) {
    g = api_print_settings_new();
    zx_set(file, name, g);
  }
  return g;
}

static Value print_setup_group(Value name) {
  return zxv_is_string(name) ? name : zx("Page Setup");
}

static Value print_settings_group(Value name) {
  return zxv_is_string(name) ? name : zx("Print Settings");
}

static Value print_read_geometry(Value file, Value name, int page) {
  Value g = print_group(file, name, 0);
  if (!zxv_truth(g)) {
    return zx_null();
  }
  Value d = print_clone(g), fields = print_margins();
  zxv_append(fields, zx("Width"));
  zxv_append(fields, zx("Height"));
  for (int i = page ? 0 : 4; i < 6; i++) {
    Value k = zx_get(fields, i), v = zx_get(g, k);
    if (!zxv_is_string(v) || !zxv_length(v)) {
      return zx_null();
    }
    double n = zx_number(v);
    if (n != n) {
      return zx_null();
    }
    zx_set(d, k, n);
  }
  return page ? api_page_setup_new_from_gvariant(d)
              : api_paper_size_new_from_gvariant(d);
}

static void api_paper_size_to_key_file(Value p, Value file, Value name) {
  print_merge(print_group(file, name, 1), api_paper_size_to_gvariant(p));
}

static Value api_paper_size_new_from_key_file(Value file, Value name) {
  if (!zxv_is_string(name)) {
    name = zx_get(zxv_property_keys(file), 0);
  }
  return print_read_geometry(file, name, 0);
}

static void api_page_setup_to_key_file(Value s, Value file, Value name) {
  print_merge(print_group(file, print_setup_group(name), 1),
              api_page_setup_to_gvariant(s));
}

static Value api_page_setup_new_from_key_file(Value file, Value name) {
  return print_read_geometry(file, print_setup_group(name), 1);
}

static double api_page_setup_load_key_file(Value s, Value file, Value name) {
  Value d = api_page_setup_new_from_key_file(file, name);
  if (!zxv_truth(d)) {
    return 0;
  }
  zx_set(s, "paper", zx_get(d, "paper"));
  zx_set(s, "Orientation", zx_get(d, "Orientation"));
  Value keys = print_margins();
  for (int i = 0; i < 4; i++) {
    Value k = zx_get(keys, i);
    zx_set(s, k, zx_get(d, k));
  }
  return 1;
}

static void api_print_settings_to_key_file(Value s, Value file, Value name) {
  print_merge(print_group(file, print_settings_group(name), 1), s);
}

static double api_print_settings_load_key_file(Value s, Value file, Value name) {
  Value group = print_group(file, print_settings_group(name), 0);
  if (!zxv_truth(group)) {
    return 0;
  }
  print_merge(s, group);
  return 1;
}

static Value api_print_settings_new_from_key_file(Value file, Value name) {
  Value s = api_print_settings_new();
  return api_print_settings_load_key_file(s, file, name) ? s : zx_null();
}

static int print_write_entry(FILE *f, Value key, Value value) {
  char *k = zxv_utf8(key), *v = zxv_utf8(value);
  int ok = fputs(k, f) >= 0 && fputc('=', f) >= 0, leading = 1;
  for (int i = 0; ok && v[i]; i++) {
    int c = (unsigned char)v[i];
    if (c == '\n' || c == '\r' || c == '\\' || (leading && (c == ' ' || c == '\t'))) {
      ok = fputc('\\', f) >= 0;
      c = c == '\n' ? 'n' : c == '\r' ? 'r' : c == ' ' ? 's' : c == '\t' ? 't' : c;
    } else {
      leading = 0;
    }
    if (ok) {
      ok = fputc(c, f) >= 0;
    }
  }
  free(k);
  free(v);
  return ok && fputc('\n', f) >= 0;
}

static double print_save(Value path, Value group, int page) {
  char *filename = zxv_utf8(path);
  FILE *f = fopen(filename, "w");
  free(filename);
  if (!f) {
    return 0;
  }
  int ok = fputs(page ? "[Page Setup]\n" : "[Print Settings]\n", f) >= 0;
  Value keys = zxv_property_keys(group);
  for (int i = 0; ok && i < zxv_length(keys); i++) {
    Value k = zx_get(keys, i);
    ok = print_write_entry(f, k, zx_get(group, k));
  }
  return fclose(f) == 0 && ok;
}

static int print_read_line(Value file, Value *group, char *line, int n) {
  int i = 0;
  while (i < n && (line[i] == ' ' || line[i] == '\t')) {
    i++;
  }
  if (i == n || line[i] == '#') {
    return 1;
  }
  if (line[i] == '[') {
    while (n > i && (line[n - 1] == ' ' || line[n - 1] == '\t')) {
      n--;
    }
    if (n <= i + 2 || line[n - 1] != ']') {
      return 0;
    }
    line[n - 1] = 0;
    *group = print_group(file, zxv_string(line + i + 1), 1);
    return 1;
  }
  if (!zxv_truth(*group)) {
    return 0;
  }
  int a = i;
  while (i < n && line[i] != '=') {
    i++;
  }
  if (i == n) {
    return 0;
  }
  int b = i++;
  while (b > a && (line[b - 1] == ' ' || line[b - 1] == '\t')) {
    b--;
  }
  if (a == b) {
    return 0;
  }
  line[b] = 0;
  while (i < n && (line[i] == ' ' || line[i] == '\t')) {
    i++;
  }
  int start = i, j = i;
  while (i < n) {
    int c = line[i++];
    if (c == '\\') {
      if (i == n) {
        return 0;
      }
      c = line[i++];
      if (c == 's') {
        c = ' ';
      } else if (c == 'n') {
        c = '\n';
      } else if (c == 'r') {
        c = '\r';
      } else if (c == 't') {
        c = '\t';
      } else if (c != '\\') {
        return 0;
      }
    }
    line[j++] = c;
  }
  line[j] = 0;
  zx_set(*group, zxv_string(line + a), zxv_string(line + start));
  return 1;
}

static Value print_load(Value path) {
  char *filename = zxv_utf8(path);
  FILE *f = fopen(filename, "r");
  free(filename);
  if (!f) {
    return zx_null();
  }
  Value file = api_print_settings_new(), group = zx_null();
  int cap = 256, n = 0;
  char *line = malloc(cap);
  int ok = line != NULL;
  while (ok) {
    int c = fgetc(f);
    if (c == EOF || c == '\n') {
      if (n && line[n - 1] == '\r') {
        n--;
      }
      line[n] = 0;
      ok = print_read_line(file, &group, line, n);
      n = 0;
      if (c == EOF) {
        break;
      }
    } else {
      if (n == cap - 1) {
        if (cap > 1073741823) {
          ok = 0;
          break;
        }
        cap *= 2;
        char *more = realloc(line, cap);
        if (!more) {
          ok = 0;
          break;
        }
        line = more;
      }
      line[n++] = c;
    }
  }
  free(line);
  if (ferror(f)) {
    ok = 0;
  }
  fclose(f);
  return ok ? file : zx_null();
}

static double api_page_setup_to_file(Value s, Value path) {
  Value file = zx_object();
  api_page_setup_to_key_file(s, file, zx_null());
  return print_save(path, zx_get(file, "Page Setup"), 1);
}

static double api_print_settings_to_file(Value s, Value path) {
  return print_save(path, s, 0);
}

static Value api_page_setup_new_from_file(Value path) {
  return api_page_setup_new_from_key_file(print_load(path), zx_null());
}

static Value api_print_settings_new_from_file(Value path) {
  return api_print_settings_new_from_key_file(print_load(path), zx_null());
}

static double api_page_setup_load_file(Value s, Value path) {
  return api_page_setup_load_key_file(s, print_load(path), zx_null());
}

static double api_print_settings_load_file(Value s, Value path) {
  return api_print_settings_load_key_file(s, print_load(path), zx_null());
}
