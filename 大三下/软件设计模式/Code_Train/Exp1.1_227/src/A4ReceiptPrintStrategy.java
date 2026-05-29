public class A4ReceiptPrintStrategy implements ReceiptPrintStrategy {
    @Override
    public void printReceipt(String orderDetails) {
        System.out.println("Printing receipt on A4 paper: \n" + orderDetails);
    }
}