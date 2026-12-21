# openmediavault-aclbackup

Experimental OpenMediaVault 8 / Debian 13 plugin for POSIX ACL backups.

> **Status: 0.2.4 alpha1 — experimental. Actual ACL restoration is disabled.**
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

## User guide

Open **Storage → ACL Backup** in the OMV web interface.

### Export

1. Select one shared folder.
2. Click the save icon (**Create server-side ACL snapshot**).
3. Wait for the export to complete. The backup history opens automatically.

The **Backups** button also opens the history without creating a snapshot. The disabled footer displays the plugin version and release date.

### Backups

| Control | Purpose |
| --- | --- |
| Download (down-arrow icon) | Download the selected snapshot to your computer. Select one backup. |
| Delete (trash icon) | Delete one or more selected snapshots after confirmation. This does not delete shared-folder files. |
| Back | Return to the export page. |

The table displays the backup filename, compressed size in bytes and date in UTC. Keep an independent copy of important snapshots.

### Restore / simulation

1. Select the original shared folder and an existing backup.
2. Click **Simulate** to validate the snapshot and run `setfacl --test`.
3. A success dialog confirms validation without modifying ACLs.

| Button | Purpose |
| --- | --- |
| Simulate | Perform a read-only restoration simulation. |
| Import ACL file | Open the native Workbench import form for uncompressed .acl or .acls files. Select the shared folder and file, then click Import. |
| Import compressed file | Open the temporary transfer page for .acl.gz or .acls.gz files. Select the shared folder and file, then click Import and simulate. |
| Restore (not enabled in this alpha) | Disabled; actual restoration is not implemented. |

Successful imports are validated and saved as compressed snapshots in the backup history. Importing does not apply permissions. The temporary transfer page also offers Download and Simulate controls.

### Language

The native Workbench interface includes a French translation catalog in version 0.2.4 alpha1. It is intended to follow the OMV interface language automatically, with English source strings as the fallback for untranslated plugin-specific labels. No separate language setting is required. French localization and switching back to English have been tested successfully on OMV 8. Fallback for other languages has not been explicitly tested. The temporary compressed-import page and technical backend errors remain in English.

## Changes in 0.2.3 alpha1

- Open backup history after successful export instead of the malformed notification.
- Automatically expire abandoned download staging files after one day.
- Reserve free disk space during import and simulation.

## Changes in 0.2.4 alpha1

- Add native French Workbench translations; French display and switching back to English verified on OMV 8.
- No changes to the ACL engine or actual restoration policy.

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
- Export-to-history navigation and isolated cleanup mechanism tested on OMV 8; confirm scheduled 24-hour retention.
- Verify fallback for other languages if needed.
- Harden snapshot validation and add comprehensive security tests.
- Implement actual restoration last, with pre-restore snapshots, explicit confirmation and rollback planning.

License: GPL-3.0-or-later.
