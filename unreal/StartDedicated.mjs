import { spawn } from 'node:child_process';
import { openSync, existsSync, mkdirSync, readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import path from 'node:path';
import dotenv from 'dotenv';
import { dedicatedConfiguration } from '../security/dedicated.js';

const root = fileURLToPath(new URL('../', import.meta.url));
const settings = { ...dotenv.parse(readFileSync(path.join(root, '.env'))), ...process.env };
const config = dedicatedConfiguration(settings);
if (!config) throw new Error('Dedicated configuration missing; run node scripts/configureDedicated.js.');
const editor = process.env.CELEST_UNREAL_EDITOR || 'E:\\Unreal_Engine_5.8\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor.exe';
const project = process.env.CELEST_UNREAL_PROJECT || 'E:\\CelestAbyss_UE\\CelestAbyss\\CelestAbyss.uproject';
if (!existsSync(editor) || !existsSync(project)) throw new Error('Unreal editor or project path missing.');
if (!process.argv.includes('--start')) {
  console.log('Dedicated launcher configuration and paths checked. Nothing started. Use --start only for the agreed game test.');
} else {
  const logDir = path.join(root, 'tmp'); mkdirSync(logDir, { recursive: true });
  const output = openSync(path.join(logDir, 'dedicated-process.log'), 'a');
  const child = spawn(editor, [project, '/Game/ThirdPerson/Lvl_ThirdPerson?game=/Script/CelestFrontendApi.CelestGameMode', '-server', '-CelestInventoryTestPickups', '-unattended', '-nosound', '-NullRHI', '-nosplash', '-DisablePlugins=ModelContextProtocol,EditorToolset,UMGToolSet,ToolsetRegistry,PythonScriptPlugin', `-port=${config.address.split(':')[1]}`, `-abslog=${path.join(logDir, 'dedicated-unreal.log')}`],
    { cwd: path.dirname(project), detached: true, windowsHide: true, stdio: ['ignore', output, output], env: { ...process.env,
      CELEST_DEDICATED_API_KEY: config.key, CELEST_BACKEND_URL: settings.CELEST_BACKEND_URL || `http://127.0.0.1:${settings.PORT || 5600}` } });
  child.on('error', () => console.error('Dedicated process failed to launch.'));
  child.unref(); console.log(`Unreal Dedicated mode launched, PID ${child.pid}. Logs: tmp/dedicated-unreal.log`);
}
