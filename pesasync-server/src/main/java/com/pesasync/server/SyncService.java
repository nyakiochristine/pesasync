package com.pesasync.server;
import java.time.Duration;

import org.springframework.stereotype.Service;
import org.springframework.transaction.annotation.Transactional;
@Service
public class SyncService {
 private final TransactionRepository transactions;
 public SyncService(TransactionRepository transactions) { this.transactions = transactions; }
 @Transactional public SyncResult sync(SyncBatchRequest batch) {
    if (batch == null || batch.transactions() == null || batch.transactions().isEmpty()) throw new IllegalArgumentException("transactions cannot be empty");
  int accepted=0, duplicates=0, flagged=0; long volume=0;
  for (SyncTransactionRequest request : batch.transactions()) {
     if (request == null || request.txId()==null || request.txId().isBlank() || request.senderPhone()==null || request.senderPhone().isBlank() || request.receiverTill()==null || request.receiverTill().isBlank() || request.amountKes()<=0 || request.timestamp()==null) throw new IllegalArgumentException("Each transaction needs an ID, sender, till, positive amount, and timestamp.");
   if (transactions.findByTransactionId(request.txId()).isPresent()) { duplicates++; continue; }
   boolean suspicious = request.amountKes() >= 50_000 || transactions.countBySenderPhoneAndTransactionTimeAfter(request.senderPhone(), request.timestamp().minus(Duration.ofSeconds(10))) >= 5;
   transactions.save(new PaymentTransaction(request.txId(), request.senderPhone(), request.receiverTill(), request.amountKes(), request.nonce(), request.timestamp(), suspicious ? TransactionStatus.FLAGGED_FRAUD : TransactionStatus.VERIFIED));
   accepted++; volume += request.amountKes(); if (suspicious) flagged++;
  }
  return new SyncResult(accepted, duplicates, flagged, volume);
 }

}
