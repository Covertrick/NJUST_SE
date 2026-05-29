public class TaskController {
    public void handleSaleRequest(double orderAmount, String orderDetails, TaxStrategy taxStrategy, ReceiptPrintStrategy receiptPrintStrategy) {
        SalesOrder salesOrder = new SalesOrder(taxStrategy, receiptPrintStrategy);

        // 计算总金额
        double totalAmount = salesOrder.calculateTotalAmount(orderAmount);
        System.out.println("Total amount with tax: " + totalAmount);

        // 打印收据
        salesOrder.printReceipt(orderDetails);
    }
}
