//POJO对象 Login
package com.fourthwork.finalworksimu_043;

public class Login {
    private String uId;
    private String uName;//学生姓名
    private String uPw;//密码
    private String uSchool;//学院
    private String udepartment;//院系

    public Login() {
        uId="";
        uName="";
        uPw="";
        uSchool="";
        udepartment="";
    }

    public Login(String uId, String uName,  String uPw,String uSchool,String udepartment) {
        this.uId = uId;
        this.uName = uName;
        this.udepartment = udepartment;
        this.uPw = uPw;
        this.uSchool = uSchool;
    }

    public String getuId() {
        return uId;
    }

    public void setuId(String uId) {
        this.uId = uId;
    }

    public String getuName() {
        return uName;
    }

    public void setuName(String uName) {
        this.uName = uName;
    }

    public String getuPw() {
        return uPw;
    }

    public void setuPw(String uPw) {
        this.uPw = uPw;
    }

    public String getuSchool() {
        return uSchool;
    }

    public void setuSchool(String uSchool) {
        this.uSchool = uSchool;
    }

    public String getUdepartment() {
        return udepartment;
    }

    public void setUdepartment(String udepartment) {
        this.udepartment = udepartment;
    }
}
