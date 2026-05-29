public class Footer1Decorator extends InvoiceDecorator {
    public Footer1Decorator(Invoice invoice) {
        super(invoice);
    }

    @Override
    public void printInvoice() {
        super.printInvoice();
        System.out.println("Footer 1: Thank you for your business!");
    }
}
