# WLED-i varukoopiad

Siia käivad kontrolleri failid. Uuenda neid pärast iga suuremat muudatust.

| Fail | Kust saab |
|---|---|
| `cfg.json` | `http://192.168.0.199/cfg.json` (või Config → Security & Updates → Backup configuration) |
| `presets.json` | `http://192.168.0.199/presets.json` (või Backup presets) |
| `ledmap.json` | `http://192.168.0.199/ledmap.json` |

**Taastamine:** Config → Security & Updates → Restore configuration / Restore presets.
Ledmapi saab üles laadida aadressil `http://192.168.0.199/edit`.

> `cfg.json` sisaldab WiFi seadeid. Kui hoidla on avalik, eemalda enne üleslaadimist `nw` ja `ap` plokkidest paroolid.

Seis: varukoopiaid pole veel lisatud (kontroller polnud 01.12.2026 kättesaadav).
