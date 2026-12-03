#!/usr/bin/env bash
set -euo pipefail

# Creates a consistent SQLite backup, including while the Spring Boot app is running.
project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
database_path="${PESASYNC_DB_PATH:-$project_root/pesasync-server/pesasync.db}"
backup_directory="${PESASYNC_BACKUP_DIR:-$project_root/backups}"
timestamp="$(date -u +%Y%m%dT%H%M%SZ)"
backup_path="$backup_directory/pesasync-$timestamp.db"

if ! command -v sqlite3 >/dev/null 2>&1; then
  echo "sqlite3 is required but was not found in PATH." >&2
  exit 1
fi

if [[ ! -f "$database_path" ]]; then
  echo "Database not found: $database_path" >&2
  echo "Start the Java server once before creating a backup." >&2
  exit 1
fi

mkdir -p "$backup_directory"
sqlite3 "$database_path" ".backup '$backup_path'"

echo "SQLite backup created: $backup_path"
