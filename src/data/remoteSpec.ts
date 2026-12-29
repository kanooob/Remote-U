export const APP_VERSION = '0.1.0';

export type TvScenario = 'http1925' | 'https1926' | 'titan403' | 'offline';
export type PadScreen = 'remote' | 'tvlist' | 'manual' | 'pairing' | 'irhelp';

export interface PhysicalMapping {
  button: string;
  keyName: string;
  description: string;
}

export const PHYSICAL_MAPPINGS: PhysicalMapping[] = [
  { button: 'Croix directionnelle', keyName: 'CursorUp / Down / Left / Right', description: 'Navigation dans les menus TV' },
  { button: 'A', keyName: 'Confirm', description: 'Validation / OK' },
  { button: 'B', keyName: 'Back', description: 'Retour (ou retour depuis un sous-écran)' },
  { button: '+ / -', keyName: 'VolumeUp / VolumeDown', description: 'Réglage du volume' },
  { button: 'R / L', keyName: 'ChannelUp / ChannelDown', description: 'Changement de chaîne' },
  { button: 'X', keyName: 'Écran TV / IP', description: 'Ouvre la recherche réseau et saisie manuelle' },
  { button: 'Y', keyName: 'Écran Aide IR', description: 'Affiche la procédure Wii U TV d’origine' },
  { button: 'HOME', keyName: 'Sortie propre', description: 'Arrête les threads réseau et quitte vers le menu Wii U' },
];

export interface RepoFileItem {
  path: string;
  role: string;
}

export const REPO_FILES: RepoFileItem[] = [
  { path: 'VERSION', role: 'Source unique de version SimVer (0.1.0)' },
  { path: '.github/workflows/build.yml', role: 'Vérification version + compilation Docker devkitPPC vers philips-remote.wuhb' },
  { path: 'homebrew/CMakeLists.txt', role: 'Configuration CMake + wut + libcurl + mbedTLS + wuhbtool' },
  { path: 'homebrew/include/version.h', role: 'Constantes nom, version et chemins SD' },
  { path: 'homebrew/include/types.h', role: 'Structures TV, config, appairage et états UI' },
  { path: 'homebrew/source/crypto.cpp', role: 'SHA-1, HMAC-SHA1, Base64 et génération device_id sans dépendance fragile' },
  { path: 'homebrew/source/json_mini.cpp', role: 'Lecture/échappement JSON minimal pour JointSPACE' },
  { path: 'homebrew/source/config.cpp', role: 'Persistance SD (config.ini) et surcharge optionnelle secret.txt' },
  { path: 'homebrew/source/jointspace.cpp', role: 'Client HTTP 1925 & HTTPS 1926, appairage PIN, Digest auth et blocage 403' },
  { path: 'homebrew/source/scanner.cpp', role: 'Scan /24 local via nn::ac::GetAssignedAddress et 8 threads OSThread' },
  { path: 'homebrew/source/gfx.cpp', role: 'Rendu OSScreen double-buffer 854×480 DRC + 1280×720 TV' },
  { path: 'homebrew/source/ui.cpp', role: 'Télécommande tactile complète, mappage physique et sous-écrans' },
  { path: 'homebrew/source/main.cpp', role: 'Boucle WHBProcIsRunning, calibration tactile VPAD et sortie propre' },
  { path: 'README.md', role: 'Guide d’installation, limite IR honnête et points JointSPACE à vérifier' },
  { path: 'LICENSE', role: 'Licence MIT' },
];

export const UNCERTAIN_POINTS: { title: string; detail: string }[] = [
  {
    title: 'Encodage auth_signature (/6/pair/grant)',
    detail: 'Selon les firmwares Android TV / Saphi, la signature HMAC-SHA1 est attendue en base64 brut ou en base64 de la chaîne hexadécimale minuscule. Une bascule SIG est intégrée et configurable via sig_mode sur la SD.',
  },
  {
    title: 'Clé partagée HMAC-SHA1',
    detail: 'La clé par défaut provient de la documentation communautaire JointSPACE v6. Si un modèle diffère, elle peut être surchargée dans sd:/wiiu/apps/philips-remote/secret.txt sans recompiler.',
  },
  {
    title: 'Champs exacts de /6/pair/grant',
    detail: 'Le format timestamp (entier vs chaîne) et le renouvellement éventuel d’auth_key varient selon les générations. À confirmer sur une TV port 1926 réelle.',
  },
  {
    title: 'Touches inconnues et API v1/v5',
    detail: 'Certains modèles répondent HTTP 400/404, d’autres HTTP 200 en ignorant la touche. Les très vieux modèles utilisant /1/ ne sont pas ciblés dans la version 0.1.0.',
  },
];

export const JOINT_SPACE_GROUPS: { label: string; keys: string[] }[] = [
  { label: 'Alimentation & TV', keys: ['Standby', 'Source', 'AmbilightOnOff', 'Info', 'Teletext', 'Subtitle'] },
  { label: 'Volume & Chaînes', keys: ['VolumeUp', 'VolumeDown', 'Mute', 'ChannelUp', 'ChannelDown'] },
  { label: 'Pavé numérique', keys: ['Digit0', 'Digit1', 'Digit2', 'Digit3', 'Digit4', 'Digit5', 'Digit6', 'Digit7', 'Digit8', 'Digit9'] },
  { label: 'Navigation', keys: ['CursorUp', 'CursorDown', 'CursorLeft', 'CursorRight', 'Confirm', 'Back', 'Home', 'Options'] },
  { label: 'Média', keys: ['PlayPause', 'Stop', 'Next', 'Previous'] },
];
