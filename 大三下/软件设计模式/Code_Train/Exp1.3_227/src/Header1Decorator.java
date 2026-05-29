public class Header1Decorator extends InvoiceDecorator {
    public Header1Decorator(Invoice invoice) {
        super(invoice);
    }

    @Override
    public void printInvoice() {
        System.out.println("Header 1: Company XYZ Invoice");
        super.printInvoice();
    }
}
