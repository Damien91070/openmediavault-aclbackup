# openmediavault-aclbackup

Experimental native OpenMediaVault 8 / Debian 13 plugin for POSIX ACL backups.

> **Status: 0.1.2 alpha — READ ONLY. Not ready for a production NAS.**
>
> This version only creates server-side ACL exports. It does **not** import,
> restore, preview, compare, or download snapshots through the browser yet.
> The Workbench/RPC integration has not been validated on a running OMV 8 VM.

## Features implemented

- Native Workbench page under **Storage → ACL Backup** (experimental).
- Lists shares from the OMV configuration database.
- Creates `getfacl` snapshots of a selected share in
  `/var/lib/openmediavault/aclbackup/` (root-only, mode `0700`).
- Captures numeric user/group IDs, owners, POSIX permissions and both access
  and default ACLs.
- Validates the share UUID and resolves the share using its OMV mountpoint
  rather than accepting a client-supplied path.
- Skips symbolic links without following them; refuses detected nested mounts and special files. Rejects
  snapshots larger than 64 MiB. Snapshots include a sanitized share name, UTC timestamp and random suffix (no overwrite).

## Important limitations

- **No restore function is available.** Do not run `setfacl --restore` on a
  production share without separately reviewing the snapshot and its paths.
- Does not export extended attributes, SELinux labels or Samba share settings.
- A share tree can change while it is being scanned/exported; symlink protection
  is best-effort, not race-free. Do not use on untrusted, concurrently mutable trees.
- Large directories and busy filesystems may take considerable time to scan.
- No ACL file download button yet: retrieve files using an authenticated secure
  transfer as root or wait for a later release.
- The snapshot only records metadata, **not data or file contents**.
- Linux `getfacl --absolute-names` records absolute paths. These exports are
  **not portable** to another filesystem/path without careful rewriting.
- Requires validation on OMV 8 before installation on a production NAS.

## Local unit tests

```sh
python3 -m unittest discover -s tests -v
php -l usr/share/openmediavault/engined/rpc/aclbackup.inc
```

## Building an experimental .deb

Build inside Debian 13 with `debhelper` installed:

```sh
dpkg-buildpackage -us -uc -b
```

Install **only on a disposable OMV 8 test VM** and validate the Workbench
navigation, RPC authorization and read-only export behavior. Never test
unreviewed plugin builds on your production NAS.

## Roadmap

- 0.1.x: production-quality read-only export plus browser download.
- 0.2.x: audited import parser and dry-run preview, no writes.
- 0.3.x: safe restoration with backups, identity mapping and rollback.
- 1.0: tested and documented release.

License: GPL-3.0-or-later.
