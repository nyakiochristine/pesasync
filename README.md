# PesaSync

> An offline-first mobile-money ledger demo built with C++17 and Java 21 / Spring Boot.

PesaSync demonstrates what a small merchant payment system can do when internet connectivity is unreliable. A fast C++ engine accepts and records payments locally, even while offline. When a connection returns, it synchronizes those payments with a Spring Boot service that stores, checks, and displays them on a dashboard.

This is a portfolio/capstone project. It is **not connected to M-Pesa, Airtel Money, banks, or real customer money**.

## Why this project exists

Small businesses and commuters can experience slow networks, delayed confirmations, duplicate payment attempts, or complete connection loss. A normal web-only payment screen cannot record anything while offline.

PesaSync explores an alternative approach:

- Accept a payment locally and immediately.
- Reject a repeated transaction ID or an amount larger than the local balance.
- Save accepted payments to disk before reporting success.
- Continue safely while the server is unavailable.
- Reconcile with a central service once connectivity returns.

## How it works

```text
                         Internet available
┌────────────────────┐         │          ┌──────────────────────────┐
│ C++ offline engine │ ────────┼────────► │ Java / Spring Boot       │
│                    │  HTTP   │          │ reconciliation service   │
│ • validates amount │         │          │                          │
│ • blocks duplicates│         │          │ • SQLite transaction DB  │
│ • writes WAL       │         │          │ • fraud-rule checks      │
│ • retries sync     │         │          │ • browser dashboard      │
└─────────┬──────────┘         │          └──────────────────────────┘
          │                    │
          ▼                    │
  offline_ledger.wal           │
  (survives a restart)         │
```

### A payment lifecycle

1. A customer payment reaches the C++ engine.
2. The engine validates the amount, sender balance, and transaction ID.
3. The engine writes the payment to its binary **write-ahead log (WAL)** before changing the in-memory balance.
4. If the app crashes, it replays the WAL at the next start and reconstructs its local state.
5. A background worker sends only unsynced records to the Java server.
6. The server stores each transaction ID only once, flags basic fraud patterns, and updates the dashboard.

## What the demo proves

| Capability | Where it happens |
| --- | --- |
| Duplicate/replay protection | C++ `Ledger` checks processed transaction IDs. |
| Insufficient-funds protection | C++ `Ledger` checks local balances. |
| Crash recovery | C++ WAL is replayed at startup. |
| Concurrent load handling | C++ stress command uses multiple worker threads. |
| Offline retry | Background sync backs off from 2 to 30 seconds. |
| Idempotent server sync | Java stores an ID once; repeat batches become duplicates. |
| Fraud indicators | Java flags large or rapid repeat transactions. |
| Visibility | Spring Boot dashboard and health endpoint. |

## Project layout

```text
pesasync/
├── pesasync-core/       C++ transaction engine, WAL, sync worker, tests
├── pesasync-server/     Spring Boot API, SQLite database, dashboard, tests
└── README.md
```

## Prerequisites

- macOS or Linux
- CMake 3.20+
- A C++17 compiler
- Java 21
- Maven 3.9+
- Docker Desktop only if you want to run the containerized version

Check your local tools:

```bash
cmake --version
c++ --version
java -version
mvn --version
```

## Quick start: run the complete local demo

Open two terminals.

### Terminal 1: start the Java dashboard and API

```bash
cd pesasync/pesasync-server
export JAVA_HOME=$(/usr/libexec/java_home -v 21)
mvn spring-boot:run
```

Open [http://localhost:8080](http://localhost:8080) in a browser.

For local development, sign in with:

```text
Username: admin
Password: pesasync-local-only
```

The health check is public at [http://localhost:8080/actuator/health](http://localhost:8080/actuator/health).

### Terminal 2: build and run the C++ engine

```bash
cd pesasync
cmake -S pesasync-core -B pesasync-core/build
cmake --build pesasync-core/build

# Create an offline payment and write it to the WAL.
cd pesasync-core
./build/pesasync-core --fresh
```

Then start continuous synchronization:

```bash
./build/pesasync-core --background-sync
```

Refresh the dashboard. The WAL transaction should appear there.

## Common demo commands

### Demonstrate crash recovery

The first command creates a fresh WAL. The second reloads it and rejects the same transaction as a duplicate.

```bash
cd pesasync-core
./build/pesasync-core --fresh
./build/pesasync-core
```

### Run a load benchmark

```bash
./build/pesasync-core --stress 10000
```

The output includes accepted transactions, durable transactions per second (TPS), and average latency.

### Run one manual sync

```bash
cd pesasync-core
./build/pesasync-core --sync
```

### Test the server API manually

```bash
curl -u admin:pesasync-local-only -X POST http://localhost:8080/api/v1/sync \
  -H 'Content-Type: application/json' \
  -d '{"transactions":[{"txId":"DEMO-001","senderPhone":"0712345678","receiverTill":"DUKA_04","amountKes":250,"nonce":1,"timestamp":"2026-12-02T11:51:00Z"}]}'
```

## Authentication and deployment credentials

Before deploying, replace the local credentials in both the Java service and C++ engine:

```bash
export PESASYNC_USERNAME=pesasync
export PESASYNC_PASSWORD='choose-a-long-unique-password'
```

The C++ sync client reads these environment variables automatically. HTTP Basic authentication must only be used behind HTTPS; local development is the exception.

## Tests

Run C++ tests for duplicate prevention, balance checking, WAL recovery, and sync checkpoints:

```bash
cmake --build pesasync-core/build
ctest --test-dir pesasync-core/build --output-on-failure
```

Run Java tests for sync idempotency and fraud rules:

```bash
cd pesasync-server
mvn test
```

## Docker (containerized Java service)

Docker is optional for local development. After installing Docker Desktop:

```bash
cd pesasync-server
cp .env.example .env
# Edit .env and choose a strong password.
docker compose up --build -d
```

The Compose service uses `restart: unless-stopped`, so it starts again after Docker restarts. SQLite storage is currently inside the container; a persistent volume and scheduled backups are the next deployment improvements.

## Local SQLite backups without Docker

Create a safe timestamped backup of the local Java database:

```bash
./scripts/backup-sqlite.sh
```

Backups are stored in `backups/` and ignored by Git. The script uses SQLite's `.backup` command, so it can run while the Java service is running.

To run it daily on macOS, copy `scripts/com.pesasync.backup.plist.template` to `~/Library/LaunchAgents/com.pesasync.backup.plist`, replace every `PROJECT_DIRECTORY` with the absolute path to this repository, then load it:

```bash
launchctl load ~/Library/LaunchAgents/com.pesasync.backup.plist
```

The template runs at 2:00 AM and writes logs to `backups/`.

## Current limitations

- This is a simulator, not an integration with a real mobile-money provider.
- Local balance and duplicate protection apply within one C++ engine. Globally preventing double spending across independent offline devices requires a central issuer or pre-authorized offline limits.
- Fraud rules are intentionally simple and explainable, not a machine-learning fraud system.
- Production deployment still needs persistent database storage, backups, HTTPS, and stronger identity management.

## Suggested evaluator demo

1. Run the C++ engine offline and show an accepted payment plus a rejected duplicate.
2. Restart the engine and show WAL recovery.
3. Run the stress command and explain TPS/latency.
4. Start the Java service and background sync worker.
5. Refresh the dashboard and show the reconciled transaction.
6. Submit a large or rapid sequence of payments and show a fraud flag.
