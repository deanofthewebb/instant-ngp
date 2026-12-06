#!/usr/bin/env python3
"""Build the Shipping iPad game, export an App Store package, validate it and send it to TestFlight.

Signing and upload use an App Store Connect API key, so no Apple account has to be signed in to
Xcode. No secret is stored in the project. The key's id, issuer id and file path come from the
environment, or from the untracked file Saved/TestFlight/asc.env:

    ASC_KEY_ID=...
    ASC_ISSUER_ID=...
    ASC_KEY_PATH=/path/to/AuthKey_<id>.p8

What must already exist (each is checked, and named when missing):
  - the bundle id of Config/DefaultEngine.ini registered with Apple, and an App Store
    provisioning profile for it installed on this Mac
  - an Apple Distribution certificate in the keychain
  - an app record for the bundle id in App Store Connect. Apple's API cannot create one: in
    App Store Connect choose Apps, +, New App, iOS, and pick the bundle id.

The package is built from the public project only. It is refused if any private role package is
found in it. Steps: build and archive (Unreal), export (Xcode), validate, then upload when
--upload is given. --wait-for-app keeps asking Apple for the app record before validating.

    python3 Tools/package-testflight.py OUT [--skip-build] [--upload] [--wait-for-app MINUTES]
"""
import argparse
import base64
import configparser
import datetime
import json
import os
from pathlib import Path
import plistlib
import subprocess
import time
import urllib.error
import urllib.request

PROJECT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ.get('UE_ROOT', '/Users/Shared/Epic Games/UE_5.8'))
SETTINGS = '/Script/MacTargetPlatform.XcodeProjectSettings'
# Xcode's export copies with /usr/bin/rsync, which starts whichever `rsync` is first on PATH as
# its other half; a newer rsync from a package manager refuses its options ("Copy failed").
SYSTEM = dict(os.environ, PATH='/usr/bin:/bin:/usr/sbin:/sbin')


def key_settings():
    values = dict(os.environ)
    local = PROJECT/'Saved/TestFlight/asc.env'
    if local.is_file():
        for line in local.read_text().splitlines():
            name, mark, value = line.partition('=')
            if mark and not name.strip().startswith('#'):
                values.setdefault(name.strip(), value.strip().strip('"'))
    try:
        key = {name: values[name] for name in ('ASC_KEY_ID', 'ASC_ISSUER_ID', 'ASC_KEY_PATH')}
    except KeyError as missing:
        raise SystemExit(f'{missing.args[0]} is not set (see this tool\'s help).')
    if not Path(key['ASC_KEY_PATH']).is_file():
        raise SystemExit('The App Store Connect key file named by ASC_KEY_PATH does not exist.')
    return key


def project_settings():
    parser = configparser.RawConfigParser(strict=False)
    parser.optionxform = str
    parser.read(PROJECT/'Config/DefaultEngine.ini')
    return (parser.get('/Script/IOSRuntimeSettings.IOSRuntimeSettings', 'BundleIdentifier'),
            parser.get(SETTINGS, 'CodeSigningTeam'))


def token(key):
    """A short-lived App Store Connect token, signed by the key file with the system's openssl."""
    def pack(data):
        return base64.urlsafe_b64encode(data).rstrip(b'=')
    now = int(time.time())
    head = pack(json.dumps({'alg': 'ES256', 'kid': key['ASC_KEY_ID'], 'typ': 'JWT'}).encode())
    body = pack(json.dumps({'iss': key['ASC_ISSUER_ID'], 'iat': now, 'exp': now+600,
                            'aud': 'appstoreconnect-v1'}).encode())
    der = subprocess.run(['/usr/bin/openssl', 'dgst', '-sha256', '-sign', key['ASC_KEY_PATH']],
                         input=head+b'.'+body, capture_output=True, check=True).stdout
    # DER: 30 len 02 len r 02 len s. The token wants r and s as 32 bytes each.
    at = 2 if der[1] < 0x80 else 2+(der[1] & 0x7f)
    numbers = []
    for _ in range(2):
        size = der[at+1]
        numbers.append(der[at+2:at+2+size].lstrip(b'\0').rjust(32, b'\0'))
        at += 2+size
    return (head+b'.'+body+b'.'+pack(numbers[0]+numbers[1])).decode()


def app_record(key, bundle):
    request = urllib.request.Request('https://api.appstoreconnect.apple.com/v1/apps?filter[bundleId]='+bundle,
                                     headers={'Authorization': 'Bearer '+token(key)})
    try:
        with urllib.request.urlopen(request, timeout=60) as reply:
            found = json.load(reply).get('data', [])
    except (urllib.error.URLError, TimeoutError) as problem:
        return None, f'App Store Connect did not answer ({problem})'
    names = [app['attributes']['name'] for app in found if app['attributes'].get('bundleId') == bundle]
    return (names[0], None) if names else (None, 'no app record')


def engine_uses_key(key):
    """Unreal's Xcode archive step signs with the key named in the user's own engine settings."""
    path = Path.home()/'Library/Application Support/Epic/Unreal Engine/Engine/Config/UserEngine.ini'
    text = path.read_text() if path.is_file() else ''
    if '['+SETTINGS+']' in text:
        if 'AppStoreConnectKeyID='+key['ASC_KEY_ID'] not in text:
            raise SystemExit(f'{path} names a different App Store Connect key. Edit it by hand.')
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text+('\n' if text and not text.endswith('\n') else '') +
                    '; Local to this Mac: the App Store Connect key Unreal\'s Xcode builds sign with.\n'
                    f'[{SETTINGS}]\nbUseAppStoreConnect=True\nAppStoreConnectIssuerID={key["ASC_ISSUER_ID"]}\n'
                    f'AppStoreConnectKeyID={key["ASC_KEY_ID"]}\n'
                    f'AppStoreConnectKeyPath=(FilePath="{key["ASC_KEY_PATH"]}")\n')
    print('wrote the key\'s id and path to', path)


def store_profile(bundle, team):
    """The name of an installed, unexpired App Store profile for the bundle id."""
    now = datetime.datetime.now(datetime.timezone.utc)
    best = None
    for folder in ('Library/Developer/Xcode/UserData/Provisioning Profiles', 'Library/MobileDevice/Provisioning Profiles'):
        for path in (Path.home()/folder).glob('*.mobileprovision'):
            decoded = subprocess.run(['/usr/bin/security', 'cms', '-D', '-i', str(path)], capture_output=True)
            if decoded.returncode:
                continue
            profile = plistlib.loads(decoded.stdout)
            rights = profile.get('Entitlements', {})
            expiry = profile['ExpirationDate'].replace(tzinfo=datetime.timezone.utc)
            if (rights.get('application-identifier') == team+'.'+bundle and not profile.get('ProvisionedDevices')
                    and not profile.get('ProvisionsAllDevices') and rights.get('get-task-allow') is False
                    and expiry > now and (best is None or expiry > best[0])):
                best = (expiry, profile['Name'])
    if not best:
        raise SystemExit(f'No App Store provisioning profile for {bundle} is installed on this Mac.')
    return best[1]


def private_names():
    """Package roots of the private roles prepared on this Mac, if any. Never printed."""
    names = set()
    for manifest in (PROJECT/'Saved/PrivateExplorer').glob('*.txt'):
        for line in manifest.read_text(encoding='utf-8-sig', errors='replace').splitlines()[:2]:
            parts = line.strip('/').split('/')
            if len(parts) > 2:
                names.add(parts[2].encode())
    return names | {b'PrivateRoleData', b'/LocalExplorer/'}


def refuse_private(folder):
    names = private_names()
    for path in folder.rglob('*'):
        if path.is_file() and path.suffix in ('.utoc', '.pak'):
            data = path.read_bytes()
            if any(name in data for name in names):
                raise SystemExit(f'A private role package is inside {path.name}. Nothing was exported or uploaded.')


def run(command, log, **options):
    with log.open('w') as output:
        code = subprocess.run(command, stdout=output, stderr=subprocess.STDOUT, **options).returncode
    if code:
        tail = ''.join(log.read_text(errors='replace').splitlines(True)[-12:])
        raise SystemExit(f'{Path(command[0]).name} failed ({code}); see {log}\n{tail}')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('out', type=Path)
    parser.add_argument('--skip-build', action='store_true', help='export the archive already in OUT')
    parser.add_argument('--upload', action='store_true', help='send the validated package to TestFlight')
    parser.add_argument('--wait-for-app', type=int, default=0, metavar='MINUTES',
                        help='wait this long for the app record to exist before validating')
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    key = key_settings()
    bundle, team = project_settings()
    profile = store_profile(bundle, team)
    engine_uses_key(key)
    if not args.skip_build:
        run([str(ENGINE/'Engine/Build/BatchFiles/RunUAT.sh'), 'BuildCookRun', f'-project={PROJECT/"LoreCoast.uproject"}',
             '-target=LoreCoast', '-platform=IOS', '-clientconfig=Shipping', '-distribution', '-build', '-cook', '-stage',
             '-pak', '-iostore', '-package', '-archive', f'-stagingdirectory={out/"stage"}',
             f'-archivedirectory={out/"product"}', '-noP4', '-unattended', '-utf8output'], out/'uat.log')
    archives = sorted((out/'product/IOS').glob('*.xcarchive'), key=lambda path: path.stat().st_mtime)
    if not archives:
        raise SystemExit(f'No archive in {out/"product/IOS"}. Run without --skip-build.')
    archive = archives[-1]
    refuse_private(out/'stage')
    refuse_private(archive)
    with (archive/'Info.plist').open('rb') as stream:
        properties = plistlib.load(stream)['ApplicationProperties']
    if properties['CFBundleIdentifier'] != bundle:
        raise SystemExit('The archive has a different bundle id.')
    options = out/'ExportOptions.plist'
    with options.open('wb') as stream:
        plistlib.dump({'method': 'app-store-connect', 'destination': 'export', 'teamID': team, 'signingStyle': 'manual',
                       'signingCertificate': 'Apple Distribution', 'provisioningProfiles': {bundle: profile},
                       'uploadSymbols': True, 'manageAppVersionAndBuildNumber': False}, stream)
    export = out/'export'
    for old in export.glob('*.ipa'):
        old.unlink()
    run(['/usr/bin/xcodebuild', '-exportArchive', '-archivePath', str(archive), '-exportOptionsPlist', str(options),
         '-exportPath', str(export), '-authenticationKeyPath', key['ASC_KEY_PATH'], '-authenticationKeyID',
         key['ASC_KEY_ID'], '-authenticationKeyIssuerID', key['ASC_ISSUER_ID']], out/'export.log', env=SYSTEM)
    package = next(export.glob('*.ipa'))
    print(f'package {package} ({package.stat().st_size/1e6:.0f} MB), version {properties["CFBundleShortVersionString"]}'
          f' build {properties["CFBundleVersion"]}')
    name, problem = app_record(key, bundle)
    waited = 0
    while not name and waited < args.wait_for_app*60:
        time.sleep(60)
        waited += 60
        name, problem = app_record(key, bundle)
    if not name:
        print(f'not validated: {problem} for {bundle}. Create it in App Store Connect (Apps, +, New App, iOS), then run\n'
              f'  python3 Tools/package-testflight.py {args.out} --skip-build' + (' --upload' if args.upload else ''))
        return 2
    print('app record:', name)
    altool = ['/usr/bin/xcrun', 'altool', '-f', str(package), '-t', 'ios', '--apiKey', key['ASC_KEY_ID'],
              '--apiIssuer', key['ASC_ISSUER_ID']]
    # altool finds the key file by its id under the folder named here.
    keys = dict(SYSTEM, API_PRIVATE_KEYS_DIR=str(Path(key['ASC_KEY_PATH']).parent))
    run(altool+['--validate-app'], out/'validate.log', env=keys)
    print('validated by App Store Connect')
    if not args.upload:
        return 0
    run(altool+['--upload-app'], out/'upload.log', env=keys)
    print('uploaded to App Store Connect; the build appears in TestFlight after Apple finishes processing it')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
