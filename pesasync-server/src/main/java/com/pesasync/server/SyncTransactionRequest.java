package com.pesasync.server;
import java.time.Instant;
public record SyncTransactionRequest(String txId, String senderPhone, String receiverTill, long amountKes, long nonce, Instant timestamp) { }
