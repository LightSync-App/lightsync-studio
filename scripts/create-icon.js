import { copyFile, mkdir } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

export async function writeStudioIcon(outputPath) {
  const root = join(dirname(fileURLToPath(import.meta.url)), '..');
  const outputDirectory = dirname(outputPath);
  await mkdir(outputDirectory, { recursive: true });
  await copyFile(join(root, 'assets', 'lightsync-studio.ico'), outputPath);
  await copyFile(join(root, 'assets', 'installer-sidebar.bmp'), join(outputDirectory, 'installer-sidebar.bmp'));
}
