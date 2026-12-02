# PesaSync

Offline-first mobile-money ledger demo built with C++17 and Java 21 / Spring Boot.

## First milestone

`pesasync-core` validates a payment, prevents the same transaction ID being processed twice, and writes every accepted transaction to a binary write-ahead log before updating memory.

```bash
cmake -S pesasync-core -B pesasync-core/build
cmake --build pesasync-core/build
./pesasync-core/build/pesasync-core
```

Run a concurrent durability benchmark (every accepted payment is flushed to disk):

```bash
./pesasync-core/build/pesasync-core --stress 10000
```

With the Java server running, upload the offline WAL to its reconciliation API:

```bash
cd pesasync-core
./build/pesasync-core --sync
```

The MVP deliberately resends the full WAL. The Java API stores a transaction ID only once, so later syncs safely report earlier records as duplicates.

Each WAL record also preserves the offline payment creation time. Older `PESAWAL1` files remain readable and migrate to the timestamped `PESAWAL2` format when the next new payment is accepted.

Run a continuous background sync worker. It syncs only records after the durable `data/sync_state` checkpoint and retries offline failures with exponential backoff from 2 seconds up to 30 seconds:

```bash
cd pesasync-core
./build/pesasync-core --background-sync
```

## Tests

Run the C++ ledger/WAL tests:

```bash
cmake --build pesasync-core/build
ctest --test-dir pesasync-core/build --output-on-failure
```

Run the Java reconciliation tests:

```bash
cd pesasync-server
mvn test
```

## Java sync service and dashboard

Start the Spring Boot service with Java 21:

```bash
export JAVA_HOME=$(/usr/libexec/java_home -v 21)
cd pesasync-server
mvn spring-boot:run
```

Open [http://localhost:8080](http://localhost:8080) to view the dashboard. Send a sample batch from another terminal:

The local credentials are `admin` / `pesasync-local-only`. Before deployment, provide a strong replacement to both the Java service and C++ engine:

```bash
export PESASYNC_USERNAME=pesasync
export PESASYNC_PASSWORD='choose-a-long-unique-password'
```

The unauthenticated health endpoint is [http://localhost:8080/actuator/health](http://localhost:8080/actuator/health). The dashboard and sync API require HTTP Basic authentication.

```bash
curl -u admin:pesasync-local-only -X POST http://localhost:8080/api/v1/sync \
  -H 'Content-Type: application/json' \
  -d '{"transactions":[{"txId":"DEMO-001","senderPhone":"0712345678","receiverTill":"DUKA_04","amountKes":250,"nonce":1,"timestamp":"2026-12-02T11:51:00Z"}]}'
```

Start a fresh demo WAL, then restart without `--fresh` to see recovery:

```bash
./pesasync-core/build/pesasync-core --fresh
./pesasync-core/build/pesasync-core
```
