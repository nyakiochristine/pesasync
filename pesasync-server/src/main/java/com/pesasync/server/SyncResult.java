package com.pesasync.server;
public record SyncResult(int accepted, int duplicates, int flaggedFraud, long acceptedVolumeKes) { }
