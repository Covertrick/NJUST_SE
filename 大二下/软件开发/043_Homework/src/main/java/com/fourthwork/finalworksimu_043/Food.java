package com.fourthwork.finalworksimu_043;

public class Food {

    private String fId;
    private String fName;
    private String fPrice;
    private String fType;

    public Food() {
        this.fId="";
        this.fName="";
        this.fPrice="";
        this.fType="";
    }

    public Food(String fId, String fName, String fPrice, String fType) {
        this.fId = fId;
        this.fName = fName;
        this.fPrice = fPrice;
        this.fType = fType;
    }

    public String getfId() {
        return fId;
    }

    public void setfId(String fId) {
        this.fId = fId;
    }

    public String getfName() {
        return fName;
    }

    public void setfName(String fName) {
        this.fName = fName;
    }

    public String getfPrice() {
        return fPrice;
    }

    public void setfPrice(String fPrice) {
        this.fPrice = fPrice;
    }

    public String getfType() {
        return fType;
    }

    public void setfType(String fType) {
        this.fType = fType;
    }
}
