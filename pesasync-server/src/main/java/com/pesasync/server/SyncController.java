package com.pesasync.server;
import org.springframework.http.HttpStatus;
import org.springframework.web.bind.annotation.*;
import org.springframework.web.server.ResponseStatusException;
@RestController @RequestMapping("/api/v1")
public class SyncController {
 private final SyncService syncService;
 public SyncController(SyncService syncService) { this.syncService=syncService; }
 @PostMapping("/sync") public SyncResult sync(@RequestBody SyncBatchRequest request) {
  try { return syncService.sync(request); } catch (IllegalArgumentException exception) { throw new ResponseStatusException(HttpStatus.BAD_REQUEST, exception.getMessage(), exception); }
 }
}
