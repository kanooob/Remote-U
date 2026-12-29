import { GamePadSimulator } from './components/GamePadSimulator';
import {
  APP_VERSION,
  JOINT_SPACE_GROUPS,
  PHYSICAL_MAPPINGS,
  REPO_FILES,
  UNCERTAIN_POINTS,
} from './data/remoteSpec';

export default function App() {
  return (
    <div className="min-h-screen bg-slate-50 text-slate-900 flex flex-col">
      {/* Top Bar Contract : 3 zones strictes séparées par gap-8 */}
      <header className="sticky top-0 z-30 bg-white/90 backdrop-blur border-b border-slate-200">
        <div className="max-w-7xl mx-auto px-6 h-16 flex items-center justify-between gap-8">
          <a
            href="#top"
            className="text-lg font-bold tracking-tight text-slate-900 whitespace-nowrap shrink-0"
          >
            Philips Remote Wii U
          </a>

          <nav className="hidden md:flex items-center gap-6 text-sm font-medium text-slate-600">
            <a
              href="#simulateur"
              className="hover:text-slate-900 transition-colors whitespace-nowrap shrink-0"
            >
              Simulateur
            </a>
            <a
              href="#protocole"
              className="hover:text-slate-900 transition-colors whitespace-nowrap shrink-0"
            >
              Protocole
            </a>
            <a
              href="#ir"
              className="hover:text-slate-900 transition-colors whitespace-nowrap shrink-0"
            >
              Aide IR
            </a>
            <a
              href="#depot"
              className="hover:text-slate-900 transition-colors whitespace-nowrap shrink-0"
            >
              Dépôt
            </a>
          </nav>

          <a
            href="#depot"
            className="px-4 py-2 text-xs font-semibold text-white bg-sky-600 hover:bg-sky-700 rounded-lg transition-colors whitespace-nowrap shrink-0"
          >
            Build Aroma .wuhb
          </a>
        </div>
      </header>

      <main id="top" className="flex-1">
        {/* En-tête éditorial sobre */}
        <section className="max-w-7xl mx-auto px-6 pt-12 pb-10 border-b border-slate-200">
          <div className="max-w-3xl space-y-4">
            <div className="flex flex-wrap items-center gap-2 text-xs text-slate-500 font-mono tabular-nums">
              <span>Homebrew Wii U Aroma (.wuhb)</span>
              <span aria-hidden="true">·</span>
              <span>SimVer {APP_VERSION}</span>
              <span aria-hidden="true">·</span>
              <span>devkitPPC + wut</span>
              <span aria-hidden="true">·</span>
              <span>Licence MIT</span>
            </div>

            <h1 className="text-3xl sm:text-5xl font-bold tracking-tight text-slate-900 leading-tight">
              Télécommande Philips JointSPACE sur le GamePad Wii U
            </h1>

            <p className="text-base text-slate-600 leading-relaxed max-w-2xl">
              Dépôt complet prêt pour GitHub Actions : détection automatique des TV Philips sur le réseau local, appairage PIN HTTPS (port 1926), prise en charge HTTP (port 1925), gestion honnête des blocages Titan OS (HTTP 403) et rappel des limites infrarouges du GamePad.
            </p>
          </div>
        </section>

        {/* Simulateur interactif GamePad */}
        <section id="simulateur" className="max-w-7xl mx-auto px-6 py-12 border-b border-slate-200">
          <div className="mb-6 space-y-1">
            <h2 className="text-2xl font-bold tracking-tight text-slate-900">
              01. Aperçu tactile du GamePad
            </h2>
            <p className="text-sm text-slate-600">
              Testez la disposition exacte des écrans embarqués dans le homebrew (<code className="font-mono text-slate-800">homebrew/source/ui.cpp</code>).
            </p>
          </div>
          <GamePadSimulator />
        </section>

        {/* Protocole JointSPACE & mappage physique */}
        <section id="protocole" className="max-w-7xl mx-auto px-6 py-12 border-b border-slate-200 space-y-10">
          <div className="grid grid-cols-1 lg:grid-cols-12 gap-8">
            <div className="lg:col-span-6 space-y-4">
              <h2 className="text-2xl font-bold tracking-tight text-slate-900">
                02. Modes réseau &amp; touches JointSPACE
              </h2>
              <p className="text-sm text-slate-600 leading-relaxed">
                Le scan reste strictement limité au sous-réseau local <code className="font-mono text-slate-800">/24</code> détecté via <code className="font-mono text-slate-800">nn::ac::GetAssignedAddress</code>. Aucune requête n’est envoyée vers Internet.
              </p>

              <div className="divide-y divide-slate-200 border border-slate-200 rounded-xl bg-white">
                <div className="p-4">
                  <div className="text-sm font-semibold text-slate-900">Anciens modèles — HTTP port 1925</div>
                  <p className="text-xs text-slate-600 mt-1">
                    Aucun appairage. <code className="font-mono">GET /6/system</code> puis <code className="font-mono">POST /6/input/key</code>.
                  </p>
                </div>
                <div className="p-4">
                  <div className="text-sm font-semibold text-slate-900">Android TV / Saphi — HTTPS port 1926</div>
                  <p className="text-xs text-slate-600 mt-1">
                    Certificat auto-signé accepté, appairage PIN unique (<code className="font-mono">/6/pair/request</code> → <code className="font-mono">/6/pair/grant</code> avec HMAC-SHA1) puis authentification HTTP Digest stockée sur la carte SD.
                  </p>
                </div>
                <div className="p-4">
                  <div className="text-sm font-semibold text-slate-900">Titan OS récent — HTTP 403</div>
                  <p className="text-xs text-slate-600 mt-1">
                    Affichage explicite d’un message indiquant que le modèle bloque l’API JointSPACE, sans échec silencieux.
                  </p>
                </div>
              </div>
            </div>

            <div className="lg:col-span-6 space-y-4">
              <h3 className="text-lg font-semibold text-slate-900">
                Boutons physiques du GamePad
              </h3>
              <div className="border border-slate-200 rounded-xl bg-white overflow-hidden">
                <table className="w-full text-left text-xs">
                  <thead className="bg-slate-50 border-b border-slate-200 text-slate-600">
                    <tr>
                      <th className="py-2.5 px-4 font-semibold">Bouton</th>
                      <th className="py-2.5 px-4 font-semibold">Action JointSPACE</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {PHYSICAL_MAPPINGS.map((row) => (
                      <tr key={row.button}>
                        <td className="py-2.5 px-4 font-medium text-slate-900 whitespace-nowrap">
                          {row.button}
                        </td>
                        <td className="py-2.5 px-4">
                          <div className="font-mono text-slate-800">{row.keyName}</div>
                          <div className="text-slate-500">{row.description}</div>
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </div>
          </div>

          <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-5 gap-4">
            {JOINT_SPACE_GROUPS.map((group) => (
              <div key={group.label} className="bg-white border border-slate-200 rounded-xl p-4 space-y-2">
                <h3 className="text-xs font-semibold text-slate-900">{group.label}</h3>
                <ul className="space-y-1 text-xs font-mono text-slate-600">
                  {group.keys.map((k) => (
                    <li key={k}>{k}</li>
                  ))}
                </ul>
              </div>
            ))}
          </div>
        </section>

        {/* Limite IR & points incertains */}
        <section id="ir" className="max-w-7xl mx-auto px-6 py-12 border-b border-slate-200 grid grid-cols-1 lg:grid-cols-12 gap-8">
          <div className="lg:col-span-5 space-y-4">
            <h2 className="text-2xl font-bold tracking-tight text-slate-900">
              03. Limite infrarouge honnête
            </h2>
            <p className="text-sm text-slate-600 leading-relaxed">
              L’émetteur infrarouge du Wii U GamePad n’est pas programmable depuis un homebrew : <code className="font-mono text-slate-800">wut</code> ne fournit aucune fonction d’émission IR. Le bouton TV d’origine reste géré exclusivement par le firmware interne.
            </p>
            <div className="bg-white border border-slate-200 rounded-xl p-5 space-y-2 text-sm text-slate-700">
              <div className="font-semibold text-slate-900">Secours officiel (Power / Volume / Source)</div>
              <ol className="list-decimal list-inside space-y-1.5 text-xs text-slate-600 leading-relaxed">
                <li>Ouvrir les Paramètres de la console Wii U.</li>
                <li>Aller dans TV → Configurer la télécommande.</li>
                <li>Choisir la marque Philips.</li>
                <li>Tester les signaux proposés jusqu’à réaction du téléviseur.</li>
              </ol>
            </div>
          </div>

          <div className="lg:col-span-7 space-y-4">
            <h2 className="text-2xl font-bold tracking-tight text-slate-900">
              04. Points JointSPACE à vérifier sur matériel réel
            </h2>
            <div className="grid grid-cols-1 sm:grid-cols-2 gap-4">
              {UNCERTAIN_POINTS.map((item) => (
                <div key={item.title} className="bg-white border border-slate-200 rounded-xl p-4 space-y-1.5">
                  <h3 className="text-sm font-semibold text-slate-900">{item.title}</h3>
                  <p className="text-xs text-slate-600 leading-relaxed">{item.detail}</p>
                </div>
              ))}
            </div>
          </div>
        </section>

        {/* Structure du dépôt & build GitHub Actions */}
        <section id="depot" className="max-w-7xl mx-auto px-6 py-12 space-y-6">
          <div className="flex flex-wrap items-end justify-between gap-4">
            <div className="space-y-1">
              <h2 className="text-2xl font-bold tracking-tight text-slate-900">
                05. Structure du dépôt &amp; build CI
              </h2>
              <p className="text-sm text-slate-600">
                Poussez le dépôt sur GitHub : le workflow compile automatiquement <code className="font-mono text-slate-800">philips-remote.wuhb</code> via <code className="font-mono text-slate-800">devkitpro/devkitppc:latest</code>.
              </p>
            </div>
            <div className="text-xs text-slate-500 font-mono tabular-nums">
              Destination SD : sd:/wiiu/apps/philips-remote.wuhb
            </div>
          </div>

          <div className="border border-slate-200 rounded-xl bg-white overflow-hidden">
            <table className="w-full text-left text-xs">
              <thead className="bg-slate-50 border-b border-slate-200 text-slate-600">
                <tr>
                  <th className="py-2.5 px-4 font-semibold">Fichier</th>
                  <th className="py-2.5 px-4 font-semibold">Rôle</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-slate-100">
                {REPO_FILES.map((file) => (
                  <tr key={file.path}>
                    <td className="py-2.5 px-4 font-mono text-slate-900 whitespace-nowrap">
                      {file.path}
                    </td>
                    <td className="py-2.5 px-4 text-slate-600">{file.role}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </section>
      </main>

      <footer className="border-t border-slate-200 bg-white">
        <div className="max-w-7xl mx-auto px-6 py-5 flex flex-wrap items-center justify-between gap-4 text-xs text-slate-500">
          <div className="flex flex-wrap items-center gap-2">
            <span>Philips Remote Wii U</span>
            <span aria-hidden="true">·</span>
            <span className="font-mono tabular-nums">SimVer {APP_VERSION}</span>
            <span aria-hidden="true">·</span>
            <span>Licence MIT</span>
          </div>
          <span>Auto-évaluation pré-1.0 : code complet, validation sur vraie Wii U et TV Philips à effectuer.</span>
        </div>
      </footer>
    </div>
  );
}
