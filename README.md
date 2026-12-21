# openmediavault-aclbackup

Experimental OpenMediaVault 8 / Debian 13 plugin for POSIX ACL backups.

> **Status: 0.2.3 alpha1 — experimental. Actual ACL restoration is disabled.**
>
> Export, browser download, deletion, dry-run simulation and native plain-text ACL import have been tested on an OMV 8 installation. A small compose share completed an export/download/import round trip with identical SHA-256 hashes of the uncompressed snapshots. This is not a comprehensive security audit or production readiness guarantee.

## Features

- Native Workbench navigation under **Storage → ACL Backup**.
- Export numeric owners, groups, POSIX permissions, access/default ACLs and special mode flags using getfacl.
- GZIP-compressed snapshots stored in `/var/lib/openmediavault/aclbackup/` (root-only).
- Unique filenames with share name, UTC timestamp and random suffix.
- Backup history, deletion and native browser download.
- Import plain `.acl` / `.acls` files through Workbench; compressed imports use a temporary separate transfer page.
- Validate imported snapshots and simulate restoration using setfacl --test, without applying ACLs.
- Imported snapshots are stored in canonical `.acl.gz` format.
- Skip symbolic links; reject detected nested mounts and special files. Export raw size limit: 1 GiB.

## Changes in 0.2.3 alpha1 (pending integration testing)

- Open backup history after successful export instead of the malformed notification.
- Automatically expire abandoned download staging files after one day.
- Reserve free disk space during import and simulation.

## Pending upstream Workbench enhancement

Native binary import is currently blocked by the Workbench fileInput component, which reads files as UTF-8 text. An optional Base64 encoding mode has been proposed upstream in [OpenMediaVault issue #2376](https://github.com/openmediavault/openmediavault/issues/2376). We are awaiting feedback from the OMV maintainers.

Until a supported binary input mechanism is available, compressed imports retain the separate transfer page. Plain-text import remains native. The goal is to remove the separate page without patching OMV core files.

## Important limitations

- Actual restoration is disabled. Do not manually apply unreviewed snapshots.
- Snapshots contain metadata, not file contents, extended attributes or Samba share settings.
- Absolute paths are not portable across different filesystem paths.
- Tree checks are best-effort, not race-free; do not use on untrusted concurrently mutable trees. Same-device bind mounts and hardlinks need further review.
- Import and download have transfer size limits; OMV HTTP/PHP limits may be lower than plugin limits.
- Large or busy shares may take considerable time to scan.
- Further security review and integration testing are required.

## Local unit tests

```sh
python3 -m unittest discover -s tests -v
php -l usr/share/openmediavault/engined/rpc/aclbackup.inc
```

## Building an experimental .deb

Build inside Debian 13 with debhelper installed:

```sh
dpkg-buildpackage -us -uc -b
```

Use a disposable OMV 8 test VM for new builds. GitHub Actions provides experimental package artifacts.

## Roadmap

- Complete native compressed import when a supported Workbench mechanism is available.
- Validate the new export-to-history navigation and automatic download staging cleanup on OMV 8.
- Harden snapshot validation and add comprehensive security tests.
- Implement actual restoration last, with pre-restore snapshots, explicit confirmation and rollback planning.

License: GPL-3.0-or-later.
