public class A5ReceiptPrintStrategy implements ReceiptPrintStrategy {
    @Override
    public void printReceipt(String orderDetails) {
        System.out.println("Printing receipt on A5 paper: \n" + orderDetails);
    }
}