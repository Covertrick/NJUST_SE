public class SalesOrder {
    private TaxStrategy taxStrategy;
    private ReceiptPrintStrategy receiptPrintStrategy;

    public SalesOrder(TaxStrategy taxStrategy, ReceiptPrintStrategy receiptPrintStrategy) {
        this.taxStrategy = taxStrategy;
        this.receiptPrintStrategy = receiptPrintStrategy;
    }

    public double calculateTotalAmount(double amount) {
        double tax = taxStrategy.calculateTax(amount);
        return amount + tax;
    }

    public void printReceipt(String orderDetails) {
        receiptPrintStrategy.printReceipt(orderDetails);
    }

    // Getter and setter for strategies if needed
    public void setTaxStrategy(TaxStrategy taxStrategy) {
        this.taxStrategy = taxStrategy;
    }

    public void setReceiptPrintStrategy(ReceiptPrintStrategy receiptPrintStrategy) {
        this.receiptPrintStrategy = receiptPrintStrategy;
    }
}
