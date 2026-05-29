public class Footer2Decorator extends InvoiceDecorator {
    public Footer2Decorator(Invoice invoice) {
        super(invoice);
    }

    @Override
    public void printInvoice() {
        super.printInvoice();
        System.out.println("Footer 2: For inquiries, contact us at support@company.com");
    }
}