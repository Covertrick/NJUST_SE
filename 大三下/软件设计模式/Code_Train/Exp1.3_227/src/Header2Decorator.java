public class Header2Decorator extends InvoiceDecorator {
    public Header2Decorator(Invoice invoice) {
        super(invoice);
    }

    @Override
    public void printInvoice() {
        System.out.println("Header 2: Invoice #12345");
        super.printInvoice();
    }
}