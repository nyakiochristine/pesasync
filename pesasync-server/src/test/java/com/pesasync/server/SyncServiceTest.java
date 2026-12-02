package com.pesasync.server;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.mockito.ArgumentMatchers.any;
import static org.mockito.ArgumentMatchers.eq;
import static org.mockito.Mockito.mock;
import static org.mockito.Mockito.never;
import static org.mockito.Mockito.verify;
import static org.mockito.Mockito.when;

import java.time.Instant;
import java.util.List;
import java.util.Optional;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.extension.ExtendWith;
import org.mockito.ArgumentCaptor;
import org.mockito.Mock;
import org.mockito.junit.jupiter.MockitoExtension;

@ExtendWith(MockitoExtension.class)
class SyncServiceTest {
    @Mock
    private TransactionRepository transactions;
    private SyncService syncService;

    @BeforeEach
    void setUp() { syncService = new SyncService(transactions); }

    @Test
    void duplicate_transaction_is_not_saved_again() {
        var request = request("DUPLICATE-001", 250);
        when(transactions.findByTransactionId(request.txId())).thenReturn(Optional.of(mock(PaymentTransaction.class)));

        SyncResult result = syncService.sync(new SyncBatchRequest(List.of(request)));

        assertEquals(0, result.accepted());
        assertEquals(1, result.duplicates());
        verify(transactions, never()).save(any());
    }

    @Test
    void large_transaction_is_flagged_for_fraud_review() {
        var request = request("LARGE-001", 50_000);
        when(transactions.findByTransactionId(request.txId())).thenReturn(Optional.empty());
        var captured = ArgumentCaptor.forClass(PaymentTransaction.class);

        SyncResult result = syncService.sync(new SyncBatchRequest(List.of(request)));

        verify(transactions).save(captured.capture());
        assertEquals(TransactionStatus.FLAGGED_FRAUD, captured.getValue().getStatus());
        assertEquals(1, result.flaggedFraud());
    }

    @Test
    void rapid_transactions_are_flagged_for_fraud_review() {
        var request = request("RAPID-001", 250);
        when(transactions.findByTransactionId(request.txId())).thenReturn(Optional.empty());
        when(transactions.countBySenderPhoneAndTransactionTimeAfter(eq(request.senderPhone()), any())).thenReturn(5L);
        var captured = ArgumentCaptor.forClass(PaymentTransaction.class);

        syncService.sync(new SyncBatchRequest(List.of(request)));

        verify(transactions).save(captured.capture());
        assertEquals(TransactionStatus.FLAGGED_FRAUD, captured.getValue().getStatus());
    }

    private SyncTransactionRequest request(String id, long amountKes) {
        return new SyncTransactionRequest(id, "0712345678", "DUKA_04", amountKes, 1, Instant.parse("2026-12-02T12:00:00Z"));
    }
}
