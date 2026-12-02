package com.pesasync.server;
import org.springframework.stereotype.Controller;
import org.springframework.ui.Model;
import org.springframework.web.bind.annotation.GetMapping;
@Controller
public class DashboardController {
 private final TransactionRepository transactions;
 public DashboardController(TransactionRepository transactions) { this.transactions=transactions; }
 @GetMapping("/") public String dashboard(Model model) {
  model.addAttribute("transactions", transactions.findTop20ByOrderByTransactionTimeDesc());
  model.addAttribute("transactionCount", transactions.count());
  model.addAttribute("totalVolume", transactions.totalVolume());
  model.addAttribute("flaggedCount", transactions.countByStatus(TransactionStatus.FLAGGED_FRAUD));
  return "dashboard";
 }
}
