package com.pesasync.server;
import jakarta.persistence.*;
import java.time.Instant;
@Entity @Table(name = "payment_transactions")
public class PaymentTransaction {
 @Id @GeneratedValue(strategy = GenerationType.IDENTITY) private Long id;
 @Column(nullable = false, unique = true) private String transactionId;
 @Column(nullable = false) private String senderPhone;
 @Column(nullable = false) private String receiverTill;
 @Column(nullable = false) private long amountKes;
 @Column(nullable = false) private long nonce;
 @Column(nullable = false) private Instant transactionTime;
 @Enumerated(EnumType.STRING) @Column(nullable = false) private TransactionStatus status;
 protected PaymentTransaction() {}
 public PaymentTransaction(String id, String sender, String till, long amount, long nonce, Instant time, TransactionStatus status) { this.transactionId=id; this.senderPhone=sender; this.receiverTill=till; this.amountKes=amount; this.nonce=nonce; this.transactionTime=time; this.status=status; }
 public String getTransactionId() { return transactionId; } public String getSenderPhone() { return senderPhone; } public String getReceiverTill() { return receiverTill; } public long getAmountKes() { return amountKes; } public TransactionStatus getStatus() { return status; }
}
