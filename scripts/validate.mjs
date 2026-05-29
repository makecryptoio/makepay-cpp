import { existsSync, readFileSync, readdirSync, statSync } from 'node:fs';
import { join, relative } from 'node:path';

const root = process.cwd();
const requiredFiles = [
  'README.md',
  'CMakeLists.txt',
  'include/makepay/client.hpp',
  'tests/client_test.cpp',
  'examples/create_payment_link.cpp',
  'docs/SETUP.md',
  'docs/ROADMAP.md',
  'docs/REPOSITORY_PROTECTION.md',
  'SECURITY.md',
  'CONTRIBUTING.md',
  'LICENSE',
  '.github/workflows/validate.yml',
  '.github/dependabot.yml',
];

const forbidden = [
  new RegExp('Jo' + 'zef', 'i'),
  new RegExp('orange' + 'btc', 'i'),
  new RegExp('vcp' + '_[A-Za-z0-9]+'),
  new RegExp('sbp' + '_[A-Za-z0-9]+'),
  new RegExp('Payments' + '2025'),
];

function fail(message) {
  console.error(`validate: ${message}`);
  process.exitCode = 1;
}

function walk(dir) {
  const entries = [];
  for (const name of readdirSync(dir)) {
    if (['.git', 'build', 'node_modules'].includes(name)) continue;
    const path = join(dir, name);
    const stat = statSync(path);
    if (stat.isDirectory()) entries.push(...walk(path));
    else entries.push(path);
  }
  return entries;
}

for (const file of requiredFiles) {
  if (!existsSync(join(root, file))) fail(`missing ${file}`);
}

const cmake = readFileSync(join(root, 'CMakeLists.txt'), 'utf8');
for (const expected of ['MakePay::makepay', 'nlohmann_json', 'OpenSSL::Crypto', 'cxx_std_17']) {
  if (!cmake.includes(expected)) fail(`CMakeLists.txt missing ${expected}`);
}

const header = readFileSync(join(root, 'include/makepay/client.hpp'), 'utf8');
for (const expected of ['PaymentLinkPayload', 'Transport', 'X-MakeCrypto-Key-Id', 'WebhookVerifier', 'HMAC']) {
  if (!header.includes(expected)) fail(`client.hpp missing ${expected}`);
}

for (const path of walk(root)) {
  const rel = relative(root, path);
  const content = readFileSync(path, 'utf8');
  for (const pattern of forbidden) {
    if (pattern.test(content)) fail(`${rel} contains forbidden pattern ${pattern}`);
  }
}

if (process.exitCode) process.exit();
console.log('validate: C++ SDK metadata and safety checks passed');

