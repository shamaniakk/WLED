# Random Pulse – valgus

See kaust sisaldab Random Pulse DJ-laua valgusega seotud asju: efektide koodi, WLED-i seadistust ja efektilaborit.
Laua ehitus (joonised, lõikelehed, juhtmestus, kaitsmed) on sellest eraldi.

## Kaustad

| Kaust | Sisu |
|---|---|
| `firmware16/` | Laua oma efektid WLED 16 jaoks (usermod `rp_effects.cpp` + `library.json`) – **kasutusel** |
| `firmware/` | Vana versioon WLED 0.15.4 jaoks (`rp_effects.h`, `apply.py`) – ainult ajalugu |
| `wled/` | Kontrolleri seadete, presetite ja ledmapi varukoopiad |
| `lab/` | Efektilabor – brauseris avatav leht efektide katsetamiseks enne WLED-i viimist |

Püsivara ehitab GitHub ise (`.github/workflows/rp-firmware.yml`), kui `rp/` kausta midagi muutub.

---

## Ribade paigutus (seis 12.12.2026, kõik ribad ühendatud ja kalibreeritud)

LED-riba: LEMLUX COB, 2 adresseeritavat pikslit 12,5 mm lõigu kohta (160 px/m, 6,25 mm/px). Voolupiirang 18 mA/px, ABL 30 A.

### Väljund 1 – GPIO16 (WLED: algus 0, pikkus 900)

| Jada | Riba | Pikslid | Indeksid | Veerud | Read |
|---|---|---|---|---|---|
| 1 | L02 | 100 | 0–99 | 4–5 | 23–72 |
| 2 | L04 | 106 | 100–205 | 2–3 | 20–72 |
| 3 | L06 | 120 | 206–325 | 0–1 | 13–72 |
| 4 | R02 | 98 | 326–423 | 20–21 | 24–72 |
| 5 | R04 | 106 | 424–529 | 22–23 | 20–72 |
| 6 | R06 | 116 | 530–645 | 24–25 | 15–72 |
| 7 | TF (ülemine esiserv) | 94 | 646–739 | 6–19 | 0–7 |
| 8 | TL (ülemine vasak) | 47 | 740–786 | 0–5 | 0–7 |
| 9 | TR (ülemine parem) | 60 | 787–846 | 20–25 | 0–9 |

### Väljund 2 – GPIO2 (WLED: algus 900, pikkus 840)

| Jada | Riba | Pikslid | Indeksid | Veerud | Read |
|---|---|---|---|---|---|
| 1 | F02 | 88 | 900–987 | 6–7 | 29–72 |
| 2 | F04 | 130 | 988–1117 | 8–9 | 8–72 |
| 3 | F06 | 118 | 1118–1235 | 10–11 | 14–72 |
| 4 | F08 | 124 | 1236–1359 | 12–13 | 11–72 |
| 5 | F09 | 130 | 1360–1489 | 14–15 | 8–72 |
| 6 | F11 | 88 | 1490–1577 | 16–17 | 29–72 |
| 7 | F13 | 122 | 1578–1699 | 18–19 | 12–72 |

Väljundite pikkustes on varu, et kalibreerimine ei vajaks taaskäivitust.

### Riba asukohad (lahtivolditud laud, X mm)

| Veerud | Riba | X (mm) |
|---|---|---|
| 0–1 | L06 | −301,5 |
| 2–3 | L04 | −215,5 |
| 4–5 | L02 | −129,5 |
| 6–7 | F02 | 123,5 |
| 8–9 | F04 | 209,5 |
| 10–11 | F06 | 299 |
| 12–13 | F08 | 381,5 |
| 14–15 | F09 | 423 |
| 16–17 | F11 | 515,5 |
| 18–19 | F13 | 601,5 |
| 20–21 | R02 | 843,5 |
| 22–23 | R04 | 929,5 |
| 24–25 | R06 | 1015,5 |

### Teadaolevad riistvara märkused

- R06 viimane LED näitab vale värvi (kiip kahjustatud), signaali annab edasi.
- TF esimesed kaks kiipi asendatud uue tükiga.
- Lõpupadja DO on pärast lõikamist tihti surnud – võta andmed eelmiselt padjalt.
- Ühenda alati GND, siis +5 V, viimasena data.

---

## Kalibreerimine

Ava **`http://192.168.0.199/kalibreeri.htm`**. Iga riba põleb oma värvi; vajuta − või + kuni riba ots klapib.
Leht kirjutab kontrollerisse `ledmap.json` ja `rp_strips.json` (pikslite arvud) ja laeb ledmapi kohe uuesti.
Pärast kalibreerimist käivita soovitud preset uuesti.

## 2D-maatriks ja ledmap

- Maatriks **26 × 73** (1898 lahtrit).
- Iga püstine riba võtab **2 veergu** (paaris- ja paaritu piksel kõrvuti).
- Püstine riba (n pikslit, baasveerg b): piksel i → rida `72 − floor(i/2)`, veerg `b + i%2`.
- Ülemine äär on volditud tulpadeks; ridu tulba kohta k sõltub pikslite arvust:

| Osa | Veerud | k (read tulbas) | Paigutus |
|---|---|---|---|
| TF | 6–19 | kuni 8 | iga piksel läheb selle esiriba veergudesse, mille kohal ta füüsiliselt on (lähim X, TF parem ots X = 650 mm); riba kohta 2 veergu × kuni 8 rida. Nii on ülemise ääre veerg c täpselt esiriba veeru c kohal. |
| TL | 0–5 | min(10, ceil(n/6)) → praegu 8 | veerg = 5 − floor(i/k), rida = i % k |
| TR | 20–25 | min(10, ceil(n/6)) → praegu 10 | veerg = 20 + floor(i/k), rida = i % k |

- Ledmap peab sisaldama võtmeid `width` ja `height`, muidu läheb WLED 1D peale.

### Segmendid ülemisele äärele

Volditud ülemise ääre tõttu peab ülemiste segment katma **kõik read 0–9** (TF 0–8, TL ja TR 0–10). Kui segment katab ainult osa ridu, tulevad ribale ühtlaste vahedega teist värvi täpid (iga k-s piksel). F04 ja F09 ülemised 4 pikslit jäävad ridadesse 8–9.

- Segment 0 hoia alati täismaatriksina.
- Playlisti salvestamisel peab olema `"o":true`.

---

## Kontroller

- Gledopto GL-C-016WL-D (ESP32), IP **192.168.0.199**
- WLED **16.0.1** + AudioReactive (PDM-mikrofon, pinid 32/15) + laua efektid (usermod `RP_effects`)
- Boot-preset: 22 (testvärvid)

### Laua efektid (püsivaras, RP_FW_VER 7)

| Efekt | ID | Heli | Liugurid |
|---|---|---|---|
| RP Topeltlained | 142 | jah | Kiirus, Laius |
| RP Kastlained | 169 | jah | Kiirus, Kõrgus |
| RP Ussid | 170 | ei | Kiirus, Ussid |
| RP Virmalised | 171 | ei | Kiirus, Laius |
| RP Hoovused | 220 | jah (rahulik) | Kiirus, Rahu |

ID-d tulevad WLED-i vabadest kohtadest. Kontrolli pärast uuendust: `http://192.168.0.199/json/eff`.

### Presetid

| Nr | Nimi |
|---|---|
| 1–2 | Vanad 1D presetid (maatriksiga ei tööta õigesti) |
| 3–8 | Heli: GEQ, Ripple Peak, Waverly, Funky Plank, DJ Light kaar, kaks gruppi |
| 9–10 | Psy: sädemed, Psy: kauged lõigud |
| 11 | Psy pidu (playlist) |
| 12 | Segmendid: üles + püstised |
| 13–15 | Strobo-värvid, Löögijooks, Psy diagonaalid |
| 16 | Strobo pidu (playlist) |
| 17–20 | RP Topeltlained, RP Kastlained, RP Ussid, RP Virmalised |
| 21 | RP ruumiline pidu (playlist) |
| 22 | Test: ribade värvid (boot, ilma helita) |
| 23 | RP Hoovused |
| 24–29 | Nice, Nice 2, Välk, Nice 3, Nuce4, Nice 6 (ülemised + püstised eraldi) |
| 30 | Test (playlist 24, 25, 27, 28) |

---

## Püsivara uuendamine

1. Muuda `firmware16/rp_effects.cpp` → GitHub ehitab automaatselt (Actions → „RP firmware"; võtab WLED v16.0.1 ja lisab usermodi).
2. Valmis fail: **Releases** → uusim `rp-N`, või otse `https://raw.githubusercontent.com/shamaniakk/WLED/fw/rp.bin`.
3. Ava `http://192.168.0.199/update`, vali fail, **Update!** Oota ~1 min.
4. Seaded, presetid ja ledmap jäävad alles.

**Tähelepanu:** WLED-i enda uuendus (ametlik fail) kustutab laua efektid. Siis tuleb ehitada uus püsivara selle WLED-i versiooni peale (`WLED_REF` töövoos).

**Turvamehhanism:** kui uus püsivara jookseb 5 korda järjest kiiresti kokku, paneb WLED ise eelmise püsivara tagasi (RP efektid kaovad). Siis vaata diagnostikat enne kui uuesti proovid.

### Diagnostika

`http://192.168.0.199/json/info` → `u` → `RP diag`, näiteks `v6 boot3 kr0 fx0 m0 t0s r0 heap101372`:

| Väli | Tähendus |
|---|---|
| `v` | püsivara versioon (`RP_FW_VER`) |
| `boot` | viimase käivituse põhjus (1 toide, 3 tarkvara, 4 paanika, 5–7 watchdog, 9 pingelang) |
| `kr` | kokkujooksmisi alates toite sisselülitamisest |
| `fx` | mis RP efekt jooksis kokkujooksmise hetkel (0 = mitte ükski, 1 Topelt, 2 Kast, 3 Ussid, 4 Virmalised, 5 Hoovused) |
| `m` | segmendi 0 efekti ID kokkujooksmise hetkel |
| `t` | mitu sekundit seade enne seda töötas |
| `r` | kokkujooksmise põhjuse kood |
| `heap` | väikseim vaba mälu |
