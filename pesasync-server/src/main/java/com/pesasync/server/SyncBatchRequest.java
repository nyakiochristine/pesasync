package com.pesasync.server;
import java.util.List;
public record SyncBatchRequest(List<SyncTransactionRequest> transactions) { }
