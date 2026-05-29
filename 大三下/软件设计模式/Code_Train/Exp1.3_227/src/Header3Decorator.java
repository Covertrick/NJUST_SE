public class Header3Decorator extends InvoiceDecorator {
    public Header3Decorator(Invoice invoice) {
        super(invoice);
    }

    @Override
    public void printInvoice() {
        System.out.println("Header 3: Date: " + java.time.LocalDate.now());
        super.printInvoice();
    }
}