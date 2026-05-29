package com.fourthwork.finalworksimu_043;

public class Order {
    private String oId;
    private String uId;
    private String oTime;
    private String oItems;
    private String totalPrice;

    public Order() {
        this.oId="";
        this.uId="";
        this.oTime="";
        this.oItems="";
        this.totalPrice="";
    }

    public Order(String oId, String uId, String oTime, String oItems, String totalPrice) {
        this.oId = oId;
        this.uId = uId;
        this.oTime = oTime;
        this.oItems = oItems;
        this.totalPrice = totalPrice;
    }

    public String getoId() {
        return oId;
    }

    public void setoId(String oId) {
        this.oId = oId;
    }

    public String getuId() {
        return uId;
    }

    public void setuId(String uId) {
        this.uId = uId;
    }

    public String getoTime() {
        return oTime;
    }

    public void setoTime(String oTime) {
        this.oTime = oTime;
    }

    public String getoItems() {
        return oItems;
    }

    public void setoItems(String oItems) {
        this.oItems = oItems;
    }

    public String getTotalPrice() {
        return totalPrice;
    }

    public void setTotalPrice(String totalPrice) {
        this.totalPrice = totalPrice;
    }
}
