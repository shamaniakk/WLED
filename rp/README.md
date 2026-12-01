# Random Pulse – valgus

See kaust sisaldab Random Pulse DJ-laua valgusega seotud asju: efektide koodi, WLED-i seadistust ja efektilaborit.
Laua ehitus (joonised, lõikelehed, juhtmestus, kaitsmed) on sellest eraldi.

## Kaustad

| Kaust | Sisu |
|---|---|
| `firmware/` | Laua oma efektid WLED-i jaoks (`rp_effects.h`) ja skript, mis lisab need WLED-i koodi (`apply.py`) |
| `wled/` | Kontrolleri seadete, presetite ja ledmapi varukoopiad |
| `lab/` | Efektilabor – brauseris avatav leht efektide katsetamiseks enne WLED-i viimist |

Püsivara ehitab GitHub ise (`.github/workflows/rp-firmware.yml`), kui `rp/` kausta midagi muutub.

---

## Ühenduslüli ehitusega: ribade paigutus

Ehituse ja valguse vahel on ainult see tabel. **Kui paigaldad uue riba või muudad jada järjekorda, uuenda siin** – selle põhjal tehakse uus ledmap.

LED-riba: LEMLUX COB, 2 adresseeritavat pikslit 12,5 mm lõigu kohta (160 px/m). Voolupiirang 18 mA/px, ABL 30 A.

### Praegu ühendatud (seis 01.12.2026)

| Väljund | Jada järjekord | Riba | Pikslid | Indeksid | Märkus |
|---|---|---|---|---|---|
| 1 (GPIO16) | 1 | TF (ülemine esiserv) | 94 | 0–93 | hinnanguline, mõõtmata |
| 1 | 2 | TL (ülemine vasak) | 48 | 94–141 | hinnanguline |
| 1 | 3 | TR (ülemine parem) | 48 | 142–189 | hinnanguline |
| 2 (GPIO2) | 1 | F02 | 88 | 192–279 | mõõdetud |
| 2 | 2 | F04 | 130 | 280–409 | mõõdetud |
| 2 | 3 | F11 | 88 | 410–497 | |
| 2 | 4 | F13 | 122 | 498–619 | mõõdetud |

WLED-is: väljund 1 algus 0, pikkus 192; väljund 2 algus 192, pikkus 428.

### Lõplik paigutus (kõik püstised ribad)

Laua lahtivolditud pilt vasakult paremale (X = riba asukoht mm):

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

Veel ühendamata: L06, L04, L02, F06, F08, F09, R02, R04, R06.

---

## 2D-maatriks ja ledmap

- Maatriks **26 × 73** (1898 lahtrit). WLED-i piirid: kõrgus/laius ≤ 128, ledmap ≤ ~2048 kirjet.
- Iga püstine riba võtab **2 veergu** (paaris- ja paaritu piksel kõrvuti).
- Read 0–7 = ülemine äär, read 8–72 = püstised (rida 72 = alumine ots).
- Ledmap peab sisaldama võtmeid `width` ja `height`, muidu läheb WLED 1D peale.

Püstine riba (n pikslit, baasveerg b): piksel i → rida `72 − floor(i/2)`, veerg `b + i%2`.

Ülemine äär:

| Osa | Veerud | Read | Paigutus |
|---|---|---|---|
| TL | 0–5 | 0–7 | veerg = 5 − floor(i/8) |
| TF | 6–19 | 0–6 | veerg = 19 − floor(i/7), rida = i % 7 |
| TR | 20–25 | 0–7 | veerg = 20 + floor(i/8) |

Ledmapi saab teha efektilabori nupuga **„Tee ledmap"**.

### Segmentide nipid

- Segment 0 hoia alati täismaatriksina (WLED-i viga: segment 0 piiride muutmisel jääb vana efekt külge).
- Playlisti salvestamisel peab olema `"o":true`.
- 1 piksli laiune riba 2D-segmendis: `grp: 80`.

---

## Kontroller

- Gledopto GL-C-016WL-D (ESP32), IP **192.168.0.199**
- WLED 0.15.4 + AudioReactive (PDM-mikrofon, pinid 32/15) + laua efektid
- Boot-preset: 3

### Laua efektid (püsivaras)

| Efekt | ID | Heli | Liugurid |
|---|---|---|---|
| RP Topeltlained | 53 | jah | Kiirus, Laius |
| RP Kastlained | 142 | jah | Kiirus, Kõrgus |
| RP Ussid | 151 | ei | Kiirus, Ussid |
| RP Virmalised | 161 | ei | Kiirus, Laius |

ID-d tulevad WLED-i vabadest kohtadest. Kontrolli pärast uuendust: `http://192.168.0.199/json/eff`.

### Presetid

| Nr | Nimi |
|---|---|
| 3 | Heli: GEQ (boot) |
| 4–8 | Heli: Ripple Peak, Waverly, Funky Plank, DJ Light kaar, kaks gruppi |
| 9–10 | Psy: sädemed, Psy: kauged lõigud |
| 11 | Psy pidu (playlist) |
| 12 | Segmendid: üles + püstised |
| 13–15 | Strobo-värvid, Löögijooks, Psy diagonaalid |
| 16 | Strobo pidu (playlist) |
| 17–20 | RP Topeltlained, RP Kastlained, RP Ussid, RP Virmalised |
| 21 | RP ruumiline pidu (playlist) |

---

## Püsivara uuendamine

1. Muuda `firmware/rp_effects.h` → GitHub ehitab automaatselt (Actions → „RP firmware").
2. Valmis fail: **Releases** → uusim `rp-N` → `WLED_0.15.4_ESP32.bin`
   (või otse `https://raw.githubusercontent.com/shamaniakk/WLED/fw/rp.bin`).
3. Ava `http://192.168.0.199/update`, vali fail, **Update!** Oota ~1 min.
4. Seaded, presetid ja ledmap jäävad alles.

**Turvamehhanism:** kui uus püsivara jookseb 5 korda järjest kiiresti kokku, paneb WLED ise eelmise püsivara tagasi (RP efektid kaovad). Siis vaata diagnostikat enne kui uuesti proovid.

### Diagnostika

`http://192.168.0.199/json/info` → `u` → `RP diag`, näiteks `v2 boot3 kr0 fx0 m0 t0s r0 heap150088`:

| Väli | Tähendus |
|---|---|
| `v` | püsivara versioon (`RP_FW_VER`) |
| `boot` | viimase käivituse põhjus (1 toide, 3 tarkvara, 4 paanika, 5–7 watchdog, 9 pingelang) |
| `kr` | kokkujooksmisi alates toite sisselülitamisest |
| `fx` | mis RP efekt jooksis kokkujooksmise hetkel (0 = mitte ükski, 1 Topelt, 2 Kast, 3 Ussid, 4 Virmalised) |
| `m` | segmendi 0 efekti ID kokkujooksmise hetkel |
| `t` | mitu sekundit seade enne seda töötas |
| `r` | kokkujooksmise põhjuse kood |
| `heap` | väikseim vaba mälu |
