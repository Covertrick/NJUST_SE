public abstract class InvoiceDecorator extends Invoice {
    protected Invoice invoice;

    public InvoiceDecorator(Invoice invoice) {
        this.invoice = invoice;
    }

    @Override
    public void printInvoice() {
        invoice.printInvoice();  // 调用原始发票打印
    }
}
