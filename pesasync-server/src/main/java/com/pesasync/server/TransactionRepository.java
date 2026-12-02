package com.pesasync.server;
import java.time.Instant;
import java.util.List;
import java.util.Optional;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;
public interface TransactionRepository extends JpaRepository<PaymentTransaction, Long> {
 Optional<PaymentTransaction> findByTransactionId(String transactionId);
 long countBySenderPhoneAndTransactionTimeAfter(String senderPhone, Instant after);
 long countByStatus(TransactionStatus status);
 List<PaymentTransaction> findTop20ByOrderByTransactionTimeDesc();
 @Query("select coalesce(sum(t.amountKes), 0) from PaymentTransaction t") long totalVolume();
}
