import { useCallback, useEffect, useRef, useState } from 'react';
import {
  ChevronDown,
  ChevronLeft,
  ChevronRight,
  ChevronUp,
  Pause,
  Play,
  Power,
  SkipBack,
  SkipForward,
  Square,
  Volume2,
  VolumeX,
} from 'lucide-react';
import { PadScreen, TvScenario } from '../data/remoteSpec';

interface LogEntry {
  id: number;
  time: string;
  keyName: string;
  method: string;
  endpoint: string;
  status: string;
  ok: boolean;
}

const SCENARIO_INFO: Record<
  TvScenario,
  { label: string; ip: string; port: number; scheme: 'http' | 'https'; banner: string; tone: 'ok' | 'warn' | 'err' }
> = {
  http1925: {
    label: 'Ancien modèle · HTTP 1925',
    ip: '192.168.1.42',
    port: 1925,
    scheme: 'http',
    banner: 'Connecté : Philips 42PFL (192.168.1.42:1925)',
    tone: 'ok',
  },
  https1926: {
    label: 'Android TV / Saphi · HTTPS 1926',
    ip: '192.168.1.58',
    port: 1926,
    scheme: 'https',
    banner: 'Connecté : Philips OLED806 (192.168.1.58:1926 · Digest)',
    tone: 'ok',
  },
  titan403: {
    label: 'Titan OS · HTTP 403',
    ip: '192.168.1.73',
    port: 1926,
    scheme: 'https',
    banner: 'API bloquée (HTTP 403) — fréquent sur Titan OS récent.',
    tone: 'err',
  },
  offline: {
    label: 'TV éteinte / autre réseau',
    ip: '192.168.1.42',
    port: 1925,
    scheme: 'http',
    banner: 'TV injoignable. Appuyez sur TV / IP pour rechercher.',
    tone: 'warn',
  },
};

export function GamePadSimulator() {
  const [scenario, setScenario] = useState<TvScenario>('http1925');
  const [screen, setScreen] = useState<PadScreen>('remote');
  const [activeKey, setActiveKey] = useState<string | null>(null);
  const [banner, setBanner] = useState(SCENARIO_INFO.http1925.banner);
  const [bannerTone, setBannerTone] = useState<'ok' | 'warn' | 'err'>('ok');
  const [manualIp, setManualIp] = useState('192.168.1.42');
  const [pinInput, setPinInput] = useState('');
  const [sigMode, setSigMode] = useState<'base64_raw' | 'base64_hex'>('base64_raw');
  const [scanProgress, setScanProgress] = useState(254);
  const [scanning, setScanning] = useState(false);
  const [logs, setLogs] = useState<LogEntry[]>([]);
  const logSeq = useRef(1);
  const flashTimer = useRef<number | null>(null);

  const info = SCENARIO_INFO[scenario];

  useEffect(() => {
    setBanner(SCENARIO_INFO[scenario].banner);
    setBannerTone(SCENARIO_INFO[scenario].tone);
  }, [scenario]);

  useEffect(() => {
    if (!scanning) return;
    const timer = window.setInterval(() => {
      setScanProgress((prev) => {
        if (prev >= 254) {
          setScanning(false);
          return 254;
        }
        return Math.min(254, prev + 22);
      });
    }, 120);
    return () => window.clearInterval(timer);
  }, [scanning]);

  const sendKey = useCallback(
    (keyName: string) => {
      setActiveKey(keyName);
      if (flashTimer.current) window.clearTimeout(flashTimer.current);
      flashTimer.current = window.setTimeout(() => setActiveKey(null), 170);

      const endpoint = `${info.scheme}://${info.ip}:${info.port}/6/input/key`;
      const now = new Date();
      const time = now.toTimeString().slice(0, 8);

      let status = '200 OK';
      let ok = true;
      let nextBanner = `OK : ${keyName} -> ${info.ip}`;
      let nextTone: 'ok' | 'warn' | 'err' = 'ok';

      if (scenario === 'titan403') {
        status = '403 Forbidden';
        ok = false;
        nextBanner = 'HTTP 403 : ce modèle bloque l’API JointSPACE (ex. Titan OS).';
        nextTone = 'err';
      } else if (scenario === 'offline') {
        status = 'Timeout';
        ok = false;
        nextBanner = 'TV éteinte ou autre réseau. Relancez une recherche (TV / IP).';
        nextTone = 'warn';
      } else if (keyName === 'AmbilightOnOff' && scenario === 'http1925') {
        status = '404 Not Found';
        ok = false;
        nextBanner = 'La touche AmbilightOnOff n’a pas répondu sur ce modèle.';
        nextTone = 'warn';
      }

      setBanner(nextBanner);
      setBannerTone(nextTone);
      setLogs((prev) => [
        { id: logSeq.current++, time, keyName, method: 'POST', endpoint, status, ok },
        ...prev.slice(0, 6),
      ]);
    },
    [info.ip, info.port, info.scheme, scenario]
  );

  // Raccourcis clavier reflétant les boutons physiques du Wii U GamePad
  useEffect(() => {
    const onKeyDown = (e: KeyboardEvent) => {
      if (screen !== 'remote') {
        if (e.key === 'Escape') setScreen('remote');
        return;
      }
      if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.key)) {
        e.preventDefault();
      }
      switch (e.key) {
        case 'ArrowUp':
          sendKey('CursorUp');
          break;
        case 'ArrowDown':
          sendKey('CursorDown');
          break;
        case 'ArrowLeft':
          sendKey('CursorLeft');
          break;
        case 'ArrowRight':
          sendKey('CursorRight');
          break;
        case 'Enter':
          sendKey('Confirm');
          break;
        case 'Escape':
        case 'Backspace':
          sendKey('Back');
          break;
        case '+':
        case '=':
          sendKey('VolumeUp');
          break;
        case '-':
          sendKey('VolumeDown');
          break;
        case 'PageUp':
          sendKey('ChannelUp');
          break;
        case 'PageDown':
          sendKey('ChannelDown');
          break;
        default:
          break;
      }
    };
    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [screen, sendKey]);

  const btnCls = (keyName: string, extra = '') =>
    `min-h-[42px] rounded-lg border text-xs font-semibold tracking-wide transition-transform duration-100 active:scale-95 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-sky-400 cursor-pointer flex items-center justify-center gap-1.5 whitespace-nowrap ${
      activeKey === keyName
        ? 'bg-sky-500 border-sky-200 text-white'
        : extra || 'bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600'
    }`;

  const bannerToneClass =
    bannerTone === 'ok'
      ? 'text-emerald-400'
      : bannerTone === 'warn'
        ? 'text-amber-300'
        : 'text-rose-400';

  const startRescan = () => {
    setScanProgress(10);
    setScanning(true);
  };

  return (
    <div className="space-y-6">
      {/* Barre de scénarios de simulation */}
      <div className="flex flex-wrap items-center justify-between gap-4 border-b border-slate-200 pb-4">
        <div className="flex flex-wrap items-center gap-1.5 bg-slate-100 p-1 rounded-lg">
          {(Object.keys(SCENARIO_INFO) as TvScenario[]).map((sc) => (
            <button
              key={sc}
              type="button"
              onClick={() => setScenario(sc)}
              className={`px-3 py-1.5 text-xs font-medium rounded-md transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                scenario === sc
                  ? 'bg-white text-slate-900 shadow-sm'
                  : 'text-slate-600 hover:text-slate-900'
              }`}
            >
              {SCENARIO_INFO[sc].label}
            </button>
          ))}
        </div>

        <div className="flex items-center gap-2 text-xs text-slate-500 font-mono tabular-nums">
          <span>DRC 854×480</span>
          <span aria-hidden="true">·</span>
          <span>Clavier actif : flèches, Entrée, +/-</span>
        </div>
      </div>

      {/* Coque GamePad + journal d'aperçu */}
      <div className="grid grid-cols-1 xl:grid-cols-12 gap-6 items-start">
        <div className="xl:col-span-8 bg-slate-900 rounded-2xl p-4 sm:p-5 border border-slate-800 shadow-sm">
          {/* En-tête minimal interne de l'écran tactile DRC */}
          <div className="flex flex-wrap items-center justify-between gap-3 mb-3 text-[11px] text-slate-400 font-mono tabular-nums">
            <span>Écran tactile du Wii U GamePad</span>
            <span>
              {screen === 'remote'
                ? `${info.scheme.toUpperCase()} · ${info.ip}:${info.port}`
                : screen === 'tvlist'
                  ? 'Liste TV / Scan local'
                  : screen === 'manual'
                    ? 'Saisie IP manuelle'
                    : screen === 'pairing'
                      ? 'Appairage PIN (port 1926)'
                      : 'Aide infrarouge'}
            </span>
          </div>

          <div className="bg-slate-950 rounded-xl border border-slate-800 p-3 sm:p-4 min-h-[420px] flex flex-col justify-between gap-3">
            {screen === 'remote' && (
              <>
                {/* Rangée supérieure : Power / Source / Ambilight / Info / TV / Aide IR */}
                <div className="grid grid-cols-3 sm:grid-cols-6 gap-2">
                  <button
                    type="button"
                    onClick={() => sendKey('Standby')}
                    className={btnCls(
                      'Standby',
                      'bg-red-600 border-red-500 text-white hover:bg-red-500'
                    )}
                  >
                    <Power className="w-3.5 h-3.5" />
                    POWER
                  </button>
                  <button type="button" onClick={() => sendKey('Source')} className={btnCls('Source')}>
                    SOURCE
                  </button>
                  <button
                    type="button"
                    onClick={() => sendKey('AmbilightOnOff')}
                    className={btnCls(
                      'AmbilightOnOff',
                      'bg-slate-800 border-slate-700 text-slate-100 hover:bg-slate-700'
                    )}
                  >
                    AMBILIGHT
                  </button>
                  <button
                    type="button"
                    onClick={() => sendKey('Info')}
                    className={btnCls(
                      'Info',
                      'bg-slate-800 border-slate-700 text-slate-100 hover:bg-slate-700'
                    )}
                  >
                    INFO
                  </button>
                  <button
                    type="button"
                    onClick={() => setScreen('tvlist')}
                    className="min-h-[42px] rounded-lg border bg-sky-600 border-sky-500 text-white hover:bg-sky-500 text-xs font-semibold tracking-wide cursor-pointer whitespace-nowrap"
                  >
                    TV / IP
                  </button>
                  <button
                    type="button"
                    onClick={() => setScreen('irhelp')}
                    className="min-h-[42px] rounded-lg border bg-slate-800 border-slate-700 text-slate-100 hover:bg-slate-700 text-xs font-semibold tracking-wide cursor-pointer whitespace-nowrap"
                  >
                    AIDE IR
                  </button>
                </div>

                {/* Corps principal 3 zones : Pavé numérique | D-Pad + OK | Volume + Chaînes */}
                <div className="grid grid-cols-1 md:grid-cols-12 gap-3 my-1">
                  {/* Pavé numérique */}
                  <div className="md:col-span-4 grid grid-cols-3 gap-2">
                    {['1', '2', '3', '4', '5', '6', '7', '8', '9'].map((d) => (
                      <button
                        key={d}
                        type="button"
                        onClick={() => sendKey(`Digit${d}`)}
                        className={btnCls(`Digit${d}`, 'bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600 text-sm font-mono tabular-nums')}
                      >
                        {d}
                      </button>
                    ))}
                    <button
                      type="button"
                      onClick={() => sendKey('Teletext')}
                      className={btnCls('Teletext', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                    >
                      TXT
                    </button>
                    <button
                      type="button"
                      onClick={() => sendKey('Digit0')}
                      className={btnCls('Digit0', 'bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600 text-sm font-mono tabular-nums')}
                    >
                      0
                    </button>
                    <button
                      type="button"
                      onClick={() => sendKey('Subtitle')}
                      className={btnCls('Subtitle', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                    >
                      SUB
                    </button>
                  </div>

                  {/* D-Pad + OK + Retour / Home / Options */}
                  <div className="md:col-span-4 flex flex-col gap-2">
                    <div className="grid grid-cols-3 gap-2 flex-1">
                      <div />
                      <button type="button" onClick={() => sendKey('CursorUp')} className={btnCls('CursorUp')}>
                        <ChevronUp className="w-4 h-4" />
                      </button>
                      <div />
                      <button type="button" onClick={() => sendKey('CursorLeft')} className={btnCls('CursorLeft')}>
                        <ChevronLeft className="w-4 h-4" />
                      </button>
                      <button
                        type="button"
                        onClick={() => sendKey('Confirm')}
                        className={btnCls(
                          'Confirm',
                          'bg-sky-600 border-sky-500 text-white hover:bg-sky-500 text-sm'
                        )}
                      >
                        OK
                      </button>
                      <button type="button" onClick={() => sendKey('CursorRight')} className={btnCls('CursorRight')}>
                        <ChevronRight className="w-4 h-4" />
                      </button>
                      <div />
                      <button type="button" onClick={() => sendKey('CursorDown')} className={btnCls('CursorDown')}>
                        <ChevronDown className="w-4 h-4" />
                      </button>
                      <div />
                    </div>

                    <div className="grid grid-cols-3 gap-2">
                      <button
                        type="button"
                        onClick={() => sendKey('Back')}
                        className={btnCls('Back', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                      >
                        RETOUR
                      </button>
                      <button type="button" onClick={() => sendKey('Home')} className={btnCls('Home')}>
                        HOME
                      </button>
                      <button
                        type="button"
                        onClick={() => sendKey('Options')}
                        className={btnCls('Options', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                      >
                        OPT
                      </button>
                    </div>
                  </div>

                  {/* Volume / Mute / Chaînes */}
                  <div className="md:col-span-4 grid grid-cols-2 gap-2">
                    <div className="flex flex-col gap-2">
                      <button
                        type="button"
                        onClick={() => sendKey('VolumeUp')}
                        className={btnCls('VolumeUp', 'flex-1 bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600')}
                      >
                        <Volume2 className="w-3.5 h-3.5" />
                        VOL +
                      </button>
                      <button
                        type="button"
                        onClick={() => sendKey('Mute')}
                        className={btnCls('Mute', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                      >
                        <VolumeX className="w-3.5 h-3.5" />
                        MUTE
                      </button>
                      <button
                        type="button"
                        onClick={() => sendKey('VolumeDown')}
                        className={btnCls('VolumeDown', 'flex-1 bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600')}
                      >
                        VOL -
                      </button>
                    </div>
                    <div className="flex flex-col gap-2">
                      <button
                        type="button"
                        onClick={() => sendKey('ChannelUp')}
                        className={btnCls('ChannelUp', 'flex-1 bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600')}
                      >
                        CH +
                      </button>
                      <button
                        type="button"
                        onClick={() => sendKey('ChannelDown')}
                        className={btnCls('ChannelDown', 'flex-1 bg-slate-700 border-slate-600 text-slate-50 hover:bg-slate-600')}
                      >
                        CH -
                      </button>
                    </div>
                  </div>
                </div>

                {/* Rangée média */}
                <div className="grid grid-cols-4 gap-2">
                  <button
                    type="button"
                    onClick={() => sendKey('Previous')}
                    className={btnCls('Previous', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                  >
                    <SkipBack className="w-3.5 h-3.5" />
                    PRÉC
                  </button>
                  <button
                    type="button"
                    onClick={() => sendKey('PlayPause')}
                    className={btnCls(
                      'PlayPause',
                      'bg-sky-600 border-sky-500 text-white hover:bg-sky-500'
                    )}
                  >
                    <Play className="w-3.5 h-3.5" />
                    <Pause className="w-3.5 h-3.5" />
                    PLAY
                  </button>
                  <button
                    type="button"
                    onClick={() => sendKey('Stop')}
                    className={btnCls('Stop', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                  >
                    <Square className="w-3.5 h-3.5" />
                    STOP
                  </button>
                  <button
                    type="button"
                    onClick={() => sendKey('Next')}
                    className={btnCls('Next', 'bg-slate-800 border-slate-700 text-slate-200 hover:bg-slate-700')}
                  >
                    SUIV
                    <SkipForward className="w-3.5 h-3.5" />
                  </button>
                </div>
              </>
            )}

            {screen === 'tvlist' && (
              <div className="space-y-3 flex-1">
                <div className="grid grid-cols-2 sm:grid-cols-4 gap-2">
                  <button
                    type="button"
                    onClick={() => setScreen('remote')}
                    className="min-h-[42px] rounded-lg bg-slate-800 border border-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    ← Retour
                  </button>
                  <button
                    type="button"
                    onClick={startRescan}
                    className="min-h-[42px] rounded-lg bg-sky-600 border border-sky-500 text-white text-xs font-semibold cursor-pointer"
                  >
                    {scanning ? 'Scan en cours…' : 'Rechercher'}
                  </button>
                  <button
                    type="button"
                    onClick={() => setScreen('manual')}
                    className="min-h-[42px] rounded-lg bg-slate-700 border border-slate-600 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    IP manuelle
                  </button>
                  <button
                    type="button"
                    onClick={() => setScreen('irhelp')}
                    className="min-h-[42px] rounded-lg bg-slate-800 border border-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    Aide IR
                  </button>
                </div>

                <div className="space-y-1.5">
                  <div className="flex justify-between text-xs text-slate-400 font-mono tabular-nums">
                    <span>Scan local 192.168.1.0/24 (ports 1925 puis 1926)</span>
                    <span>{scanProgress}/254</span>
                  </div>
                  <div className="h-2 bg-slate-800 rounded overflow-hidden">
                    <div
                      className="h-full bg-sky-500 transition-all duration-100"
                      style={{ width: `${Math.round((scanProgress / 254) * 100)}%` }}
                    />
                  </div>
                </div>

                <div className="space-y-2 pt-1">
                  <button
                    type="button"
                    onClick={() => {
                      setScenario('http1925');
                      setScreen('remote');
                    }}
                    className="w-full text-left p-3 rounded-lg bg-slate-800 border border-slate-700 hover:border-sky-500 transition-colors cursor-pointer"
                  >
                    <div className="text-sm font-semibold text-slate-100">Philips 42PFL (Salon)</div>
                    <div className="text-xs text-slate-400 font-mono tabular-nums mt-0.5">
                      192.168.1.42:1925 · HTTP sans appairage
                    </div>
                  </button>

                  <button
                    type="button"
                    onClick={() => {
                      setScenario('https1926');
                      setScreen('pairing');
                    }}
                    className="w-full text-left p-3 rounded-lg bg-slate-800 border border-slate-700 hover:border-sky-500 transition-colors cursor-pointer"
                  >
                    <div className="text-sm font-semibold text-slate-100">Philips OLED806</div>
                    <div className="text-xs text-slate-400 font-mono tabular-nums mt-0.5">
                      192.168.1.58:1926 · HTTPS + Appairage PIN requis
                    </div>
                  </button>

                  <button
                    type="button"
                    onClick={() => {
                      setScenario('titan403');
                      setScreen('remote');
                    }}
                    className="w-full text-left p-3 rounded-lg bg-rose-950/50 border border-rose-900 hover:border-rose-600 transition-colors cursor-pointer"
                  >
                    <div className="text-sm font-semibold text-rose-100">TV Philips (Titan OS)</div>
                    <div className="text-xs text-rose-300 font-mono tabular-nums mt-0.5">
                      192.168.1.73:1926 · HTTP 403 (API bloquée par le modèle)
                    </div>
                  </button>
                </div>
              </div>
            )}

            {screen === 'manual' && (
              <div className="space-y-4 flex-1">
                <div className="flex items-center justify-between">
                  <button
                    type="button"
                    onClick={() => setScreen('tvlist')}
                    className="px-4 py-2 rounded-lg bg-slate-800 border border-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    ← Retour
                  </button>
                  <span className="text-xs text-slate-300 font-medium">Saisie manuelle IP locale</span>
                </div>
                <div className="grid grid-cols-1 sm:grid-cols-12 gap-3 items-start">
                  <div className="sm:col-span-8 space-y-2">
                    <div className="bg-slate-800 border border-sky-500 rounded-lg py-3 px-4 text-center font-mono text-xl text-white tabular-nums">
                      {manualIp || '192.168.1.X'}
                    </div>
                    <div className="grid grid-cols-3 gap-2">
                      {['1', '2', '3', '4', '5', '6', '7', '8', '9', '.', '0', 'DEL'].map((k) => (
                        <button
                          key={k}
                          type="button"
                          onClick={() =>
                            setManualIp((prev) =>
                              k === 'DEL' ? prev.slice(0, -1) : prev.length < 15 ? prev + k : prev
                            )
                          }
                          className="min-h-[42px] rounded-lg bg-slate-700 border border-slate-600 text-slate-50 text-xs font-mono font-semibold cursor-pointer hover:bg-slate-600"
                        >
                          {k}
                        </button>
                      ))}
                    </div>
                  </div>
                  <div className="sm:col-span-4 flex flex-col gap-2">
                    <button
                      type="button"
                      onClick={() => {
                        setScenario('http1925');
                        setScreen('remote');
                      }}
                      className="min-h-[48px] rounded-lg bg-sky-600 text-white text-xs font-semibold cursor-pointer"
                    >
                      Tester HTTP 1925
                    </button>
                    <button
                      type="button"
                      onClick={() => {
                        setScenario('https1926');
                        setScreen('pairing');
                      }}
                      className="min-h-[48px] rounded-lg bg-emerald-600 text-white text-xs font-semibold cursor-pointer"
                    >
                      Tester HTTPS 1926
                    </button>
                    <button
                      type="button"
                      onClick={() => setManualIp('')}
                      className="min-h-[42px] rounded-lg bg-slate-800 border border-slate-700 text-slate-200 text-xs font-semibold cursor-pointer"
                    >
                      Effacer
                    </button>
                  </div>
                </div>
              </div>
            )}

            {screen === 'pairing' && (
              <div className="space-y-4 flex-1">
                <div className="flex items-center justify-between gap-2">
                  <button
                    type="button"
                    onClick={() => setScreen('tvlist')}
                    className="px-4 py-2 rounded-lg bg-slate-800 border border-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    ← Retour
                  </button>
                  <span className="text-xs text-slate-300 font-medium">Appairage PIN · 192.168.1.58</span>
                  <button
                    type="button"
                    onClick={() => setPinInput('')}
                    className="px-3 py-2 rounded-lg bg-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    Nouveau PIN
                  </button>
                </div>

                <div className="grid grid-cols-1 sm:grid-cols-12 gap-3 items-start">
                  <div className="sm:col-span-8 space-y-2">
                    <div className="bg-slate-800 border border-sky-500 rounded-lg py-3 px-4 text-center font-mono text-2xl tracking-[0.4em] text-white tabular-nums">
                      {pinInput.padEnd(4, '_')}
                    </div>
                    <div className="grid grid-cols-3 gap-2">
                      {['1', '2', '3', '4', '5', '6', '7', '8', '9', 'CLR', '0', 'DEL'].map((k) => (
                        <button
                          key={k}
                          type="button"
                          onClick={() =>
                            setPinInput((prev) =>
                              k === 'CLR'
                                ? ''
                                : k === 'DEL'
                                  ? prev.slice(0, -1)
                                  : prev.length < 4
                                    ? prev + k
                                    : prev
                            )
                          }
                          className="min-h-[42px] rounded-lg bg-slate-700 border border-slate-600 text-slate-50 text-xs font-mono font-semibold cursor-pointer hover:bg-slate-600"
                        >
                          {k}
                        </button>
                      ))}
                    </div>
                  </div>
                  <div className="sm:col-span-4 flex flex-col gap-2">
                    <button
                      type="button"
                      onClick={() => {
                        if (pinInput.length === 4) {
                          setBanner('Appairage simulé réussi. Identifiants stockés sur SD (config.ini).');
                          setBannerTone('ok');
                          setScreen('remote');
                        }
                      }}
                      className="min-h-[52px] rounded-lg bg-emerald-600 hover:bg-emerald-500 text-white text-xs font-semibold cursor-pointer"
                    >
                      Valider PIN
                    </button>
                    <button
                      type="button"
                      onClick={() =>
                        setSigMode((m) => (m === 'base64_raw' ? 'base64_hex' : 'base64_raw'))
                      }
                      className="min-h-[48px] rounded-lg bg-slate-800 border border-slate-700 text-slate-200 text-xs font-mono cursor-pointer"
                    >
                      {sigMode === 'base64_raw' ? 'SIG : B64 BRUT' : 'SIG : B64 HEX'}
                    </button>
                    <p className="text-[11px] text-slate-400 leading-relaxed pt-1">
                      Signature HMAC-SHA1 avec la clé partagée JointSPACE + HTTP Digest ensuite.
                    </p>
                  </div>
                </div>
              </div>
            )}

            {screen === 'irhelp' && (
              <div className="space-y-3 flex-1">
                <div className="flex items-center justify-between">
                  <button
                    type="button"
                    onClick={() => setScreen('remote')}
                    className="px-4 py-2 rounded-lg bg-slate-800 border border-slate-700 text-slate-100 text-xs font-semibold cursor-pointer"
                  >
                    ← Retour
                  </button>
                  <span className="text-xs text-slate-300 font-medium">Aide infrarouge (limite Wii U)</span>
                </div>
                <div className="bg-slate-800 rounded-lg border border-slate-700 p-4 space-y-2.5 text-sm leading-relaxed">
                  <p className="text-amber-300 font-medium">
                    L’émetteur infrarouge du GamePad n’est pas programmable depuis un homebrew.
                  </p>
                  <p className="text-slate-300 text-xs">
                    wut n’expose aucune API d’émission IR. Le mode de secours officiel reste limité à Power, Volume et Source :
                  </p>
                  <ol className="list-decimal list-inside text-xs text-slate-300 space-y-1">
                    <li>Ouvrir les Paramètres de la console Wii U.</li>
                    <li>Choisir TV → Configurer la télécommande.</li>
                    <li>Sélectionner la marque Philips.</li>
                    <li>Tester les types de signal proposés jusqu’à réaction de la TV.</li>
                  </ol>
                  <p className="text-emerald-400 text-xs pt-1">
                    Pour toutes les touches, cette application passe par le réseau local (API JointSPACE).
                  </p>
                </div>
              </div>
            )}

            {/* Barre d'état en bas de l'écran tactile DRC */}
            <div className="bg-slate-900 border border-slate-800 rounded-lg px-3 py-2 flex items-center justify-between gap-2 text-xs">
              <span className={`font-mono truncate ${bannerToneClass}`}>{banner}</span>
              {scenario === 'offline' && screen === 'remote' && (
                <button
                  type="button"
                  onClick={() => setScreen('tvlist')}
                  className="text-sky-400 hover:text-sky-300 font-medium whitespace-nowrap shrink-0 cursor-pointer"
                >
                  Rechercher
                </button>
              )}
            </div>
          </div>
        </div>

        {/* Panneau latéral : Aperçu des requêtes JointSPACE envoyées */}
        <div className="xl:col-span-4 bg-white rounded-xl border border-slate-200 p-5 space-y-4">
          <div className="flex items-center justify-between">
            <h3 className="text-sm font-semibold text-slate-900">Requêtes JointSPACE simulées</h3>
            {logs.length > 0 && (
              <button
                type="button"
                onClick={() => setLogs([])}
                className="text-xs text-slate-500 hover:text-slate-900 cursor-pointer"
              >
                Vider
              </button>
            )}
          </div>

          <p className="text-xs text-slate-500 leading-relaxed">
            Aperçu local dans le navigateur : aucune requête réseau réelle n’est émise depuis cette page web. Sur la Wii U, chaque touche exécute <code className="font-mono text-slate-700">POST /6/input/key</code> sur le réseau local.
          </p>

          {logs.length === 0 ? (
            <div className="rounded-lg bg-slate-50 border border-slate-200 p-4 text-xs text-slate-500">
              Cliquez sur une touche du GamePad (ou utilisez les flèches du clavier) pour afficher le JSON exact envoyé à la TV Philips.
            </div>
          ) : (
            <div className="divide-y divide-slate-100">
              {logs.map((entry) => (
                <div key={entry.id} className="py-2.5 first:pt-0 last:pb-0 space-y-1">
                  <div className="flex items-center justify-between gap-2 text-xs font-mono tabular-nums">
                    <span className="font-semibold text-slate-900">{entry.keyName}</span>
                    <span className={entry.ok ? 'text-emerald-700' : 'text-rose-700'}>
                      {entry.status}
                    </span>
                  </div>
                  <div className="text-[11px] text-slate-500 font-mono truncate">
                    {entry.time} · {entry.method} {entry.endpoint}
                  </div>
                  <div className="text-[11px] font-mono text-slate-700 bg-slate-50 px-2 py-1 rounded border border-slate-100">
                    {`{"key": "${entry.keyName}"}`}
                  </div>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>
    </div>
  );
}
