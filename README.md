# Philips Remote Wii U

Télécommande complète pour téléviseurs **Philips** sous forme de homebrew **Wii U Aroma** (`.wuhb`), affichée sur l'écran tactile du GamePad et pilotée via l'API locale **JointSPACE v6** (HTTP port `1925` ou HTTPS port `1926`).

- **Version actuelle (SimVer)** : `0.1.0`
- **Licence** : [MIT](LICENSE)
- **Toolchain** : devkitPPC + wut (build automatisé via GitHub Actions)

---

## Auto-évaluation de version (SimVer `0.1.0`)

La version est synchronisée dans `VERSION`, `package.json`, `homebrew/CMakeLists.txt`, `homebrew/include/version.h` et vérifiée automatiquement par GitHub Actions :

- **`0` (pré-1.0)** : l'application est complète au niveau source et compilation CI, mais n'a **pas encore été validée sur une vraie Wii U et tous les modèles de TV Philips** (en particulier la variante exacte de signature HMAC-SHA1 du port `1926` selon les firmwares). Le passage en `1.0.0` est réservé à une version testée sur matériel réel.
- **`1`** : premier ensemble fonctionnel complet (toutes les touches, scan `/24` local, appairage PIN, configuration SD, écran d'aide IR, mappage physique GamePad).
- **`0`** : révision initiale.

---

## Limite matérielle infrarouge (IR) — importante et honnête

**L'émetteur infrarouge du Wii U GamePad n'est PAS programmable depuis un homebrew.**

- `wut` et les API publiques Cafe OS n'exposent **aucune fonction d'émission IR**.
- Le bouton TV physique d'origine est géré directement par le firmware interne du GamePad avec ses propres codes préprogrammés.
- Ce projet **n'essaie jamais d'émettre de l'IR** et n'inclut aucune fausse API IR.

### Mode de secours officiel (limité)

Un écran **Aide IR** intégré dans l'application rappelle la procédure Nintendo :

1. Ouvrir les **Paramètres de la console** Wii U.
2. Aller dans **TV > Configurer la télécommande**.
3. Sélectionner la marque **Philips**.
4. Tester les types de signal proposés jusqu'à réaction de la TV.

Ce mode de secours ne couvre que **Power / Volume / Source**. Pour l'ensemble des touches (flèches, pavé numérique, lecture, Ambilight, etc.), l'application passe exclusivement par le **réseau local Wi-Fi/Ethernet** via JointSPACE.

---

## Installation sur Wii U (Aroma)

1. Télécharger `philips-remote.wuhb` depuis l'onglet **Actions** (ou **Releases**) du dépôt GitHub.
2. Copier le fichier sur la carte SD dans :
   ```text
   sd:/wiiu/apps/philips-remote.wuhb
   ```
3. Vérifier que la Wii U et la TV Philips sont connectées au **même réseau local**.
4. Lancer **Philips Remote** depuis le menu Wii U (Aroma).

La configuration et les identifiants d'appairage sont stockés dans :

```text
sd:/wiiu/apps/philips-remote/config.ini
```

---

## Détection automatique de la TV (réseau local uniquement)

Au premier lancement :

1. L'application récupère l'adresse IPv4 locale de la Wii U via `nn::ac::GetAssignedAddress`.
2. Elle calcule le sous-réseau `/24` correspondant et lance un scan parallèle par lots (8 threads `OSThread`) sur les adresses `.1` à `.254` :
   - test HTTP `1925` (`GET /6/system`) en premier,
   - puis test HTTPS `1926` (`GET /6/system`, certificat auto-signé accepté).
3. **Aucune requête vers Internet** n'est effectuée : toute adresse hors plages locales privées (RFC 1918 / `169.254.x.x`) est refusée.
4. Toute TV qui répond apparaît dans une liste (nom/modèle si renvoyé par `/6/system`, sinon IP). L'utilisateur sélectionne sa TV et le choix est sauvegardé sur la carte SD.
5. Une **saisie manuelle de l'IP** et un bouton **Rechercher** restent accessibles à tout moment (bouton `TV / IP` ou touche physique `X`).
6. Si la TV sauvegardée ne répond plus au démarrage ou lors d'un appui, l'application affiche un message clair et propose d'ouvrir immédiatement une nouvelle recherche.

---

## Protocoles JointSPACE & appairage PIN

### Anciens modèles — HTTP port `1925`
- Aucun appairage requis.
- Sonde : `GET http://<ip>:1925/6/system`
- Touches : `POST http://<ip>:1925/6/input/key` avec `{"key": "VolumeUp"}`

### Modèles récents Android TV / Saphi — HTTPS port `1926`
- Certificat TLS auto-signé accepté (`CURLOPT_SSL_VERIFYPEER = 0`).
- Appairage unique :
  1. `POST https://<ip>:1926/6/pair/request` -> la TV affiche un code PIN à 4 chiffres.
  2. Saisie du PIN sur l'écran tactile du GamePad.
  3. Signature **HMAC-SHA1** avec la clé partagée JointSPACE connue et validation par `POST /6/pair/grant` (authentification HTTP Digest).
  4. Les identifiants (`device_id` et `auth_key`) sont sauvegardés dans `config.ini` sur la SD.

### Modèles Titan OS récents — réponse HTTP `403`
Sur certains téléviseurs **Titan OS** récents, l'API JointSPACE répond **HTTP 403 Forbidden**. L'application n'échoue pas silencieusement : elle affiche un message explicite indiquant que ce modèle bloque l'API.

---

## Touches prises en charge

Noms JointSPACE envoyés via `POST /6/input/key` :

- **Alimentation / Entrée / Options TV** : `Standby`, `Source`, `AmbilightOnOff`, `Info`, `Teletext`, `Subtitle`
- **Volume & Chaînes** : `VolumeUp`, `VolumeDown`, `Mute`, `ChannelUp`, `ChannelDown`
- **Pavé numérique** : `Digit0` à `Digit9`
- **Navigation** : `CursorUp`, `CursorDown`, `CursorLeft`, `CursorRight`, `Confirm`, `Back`, `Home`, `Options`
- **Média** : `PlayPause`, `Stop`, `Next`, `Previous`

Si une touche n'est pas reconnue par le modèle (ex. `AmbilightOnOff` sur une TV sans Ambilight), l'application ne plante pas et affiche un message discret indiquant que la touche n'a pas répondu.

### Mappage des boutons physiques du GamePad

| Bouton GamePad | Action |
|---|---|
| Croix directionnelle | `CursorUp` / `CursorDown` / `CursorLeft` / `CursorRight` |
| `A` | `Confirm` (OK) |
| `B` | `Back` (ou retour à la télécommande depuis un sous-écran) |
| `+` / `-` | `VolumeUp` / `VolumeDown` |
| `R` / `L` | `ChannelUp` / `ChannelDown` |
| `X` | Ouvrir **TV / IP** (liste & recherche réseau) |
| `Y` | Ouvrir **Aide IR** |
| `HOME` | Sortie propre vers le menu Wii U (arrêt des threads réseau avant fermeture) |

---

## Points JointSPACE incertains à vérifier sur matériel réel

Conformément au principe de ne pas inventer d'API ni de comportement non vérifié :

1. **Encodage de `auth_signature` (`/6/pair/grant`)** : selon les versions de firmware Philips (Android TV / Saphi), la signature HMAC-SHA1 attendue peut être soit `base64(hmac_sha1_bytes)`, soit `base64(lowercase_hex(hmac_sha1_bytes))`. L'écran d'appairage propose un bouton **SIG: B64 BRUT / B64 HEX** (également modifiable via `sig_mode=` dans `config.ini`).
2. **Clé partagée HMAC-SHA1** : la clé par défaut intégrée provient de la documentation communautaire JointSPACE v6. Si un modèle utilise une clé différente, vous pouvez la surcharger sans recompiler en plaçant la chaîne base64 sur une ligne dans `sd:/wiiu/apps/philips-remote/secret.txt`.
3. **Contenu exact de `/6/pair/request` et `/6/pair/grant`** : les champs `auth_key`, `timestamp` et `auth_AppId: "1"` sont ceux documentés par les implémentations open-source (`pylips`, `ha-philipsjs`), mais certains firmwares peuvent renvoyer un `auth_key` permanent différent ou attendre `auth_timestamp` en entier plutôt qu'en chaîne. Ce point doit être validé sur une TV port `1926` réelle.
4. **Codes HTTP des touches inconnues** : certaines TV Philips renvoient `400`/`404` pour une touche non supportée, d'autres renvoient `200 OK` tout en l'ignorant. L'application gère les deux cas proprement.
5. **Version API `/6/system`** : les très anciens modèles (JointSPACE v1/v5) exposent `/1/system` et `/1/input/key` au lieu de `/6/`. Seule la branche `/6/` demandée est implémentée dans la `0.1.0`.
6. **Calibration tactile `VPADGetTPCalibratedPoint`** : le mapping `1280×720 → 854×480` suit le comportement standard de `wut`, mais mérite une vérification rapide de précision sur les bords d'une vraie Wii U.

---

## Compilation (GitHub Actions & local)

### Automatique (GitHub Actions)
Le workflow `.github/workflows/build.yml` :
1. Vérifie que la version SimVer est strictement identique dans `VERSION`, `package.json`, `homebrew/CMakeLists.txt` et `homebrew/include/version.h`.
2. Utilise l'image Docker officielle `devkitpro/devkitppc:latest`.
3. Installe/vérifie `wiiu-dev`, `wiiu-curl`, `wiiu-mbedtls`, `wiiu-zlib`.
4. Compile `philips_remote.rpx` puis génère **`philips-remote.wuhb`**.
5. Publie l'artefact `.wuhb` (et l'attache à la GitHub Release sur les tags `v*`).

### Compilation locale
```bash
export DEVKITPRO=/opt/devkitpro
dkp-pacman -S wiiu-dev wiiu-curl wiiu-mbedtls wiiu-zlib
cmake -B homebrew/build -S homebrew -DCMAKE_BUILD_TYPE=Release
cmake --build homebrew/build --parallel
```

---

## Aperçu web compagnon

La racine du dépôt inclut une petite interface web (`src/`) qui permet au service de démarrer proprement et offre :
- un **simulateur tactile du GamePad Wii U** (854×480) envoyant les noms de touches JointSPACE en direct dans un journal d'aperçu,
- un aperçu de la détection réseau, de l'appairage PIN, du cas `HTTP 403` Titan OS et de l'écran d'aide IR,
- la documentation synthétique et l'accès aux fichiers clés du dépôt homebrew.

```bash
npm install
npm run dev
```

---

## Licence

Distribué sous licence **MIT**. Voir [LICENSE](LICENSE).
