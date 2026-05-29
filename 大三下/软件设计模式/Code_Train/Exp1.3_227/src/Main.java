public class Main {
    public static void main(String[] args) {
        // 基本发票
        Invoice invoice = new Invoice();

        // 用户需求：表头1，页脚2
        Invoice decoratedInvoice = new Header1Decorator(new Footer2Decorator(invoice));
        decoratedInvoice.printInvoice();

        System.out.println("\n-----");

        // 用户需求：表头2，表头3，页脚1
        Invoice decoratedInvoice2 = new Header2Decorator(new Header3Decorator(new Footer1Decorator(invoice)));
        decoratedInvoice2.printInvoice();
    }
}
