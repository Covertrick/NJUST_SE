package com.fourthwork.finalworksimu_043;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.util.ArrayList;
import java.util.List;

public class LoginDAO {

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //自行修改！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！！
    static final String JDBC_DRIVER="com.mysql.cj.jdbc.Driver";//mysql8.0及以上版本
    //static final String JDBC_DRIVER="com.mysql.jdbc.Driver"; mysql8.0以下版本
    static final String DB_NAME="043_jdbc";//数据库名称
    static final String USER="root";//数据库账户名
    static final String PASS="jin123456";//数据库密码
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    static final String DB_URL="jdbc:mysql://localhost:3306/"+DB_NAME+"?useSSL=false&allowPublicKeyRetrieval=true";
    private Connection conn;
    private List<Login> data;
    public LoginDAO()
    {
        try {
            Class.forName(JDBC_DRIVER);
            System.out.println("LoginDAO:注册JDBC驱动......");
            this.conn= DriverManager.getConnection(DB_URL,USER,PASS);
            System.out.println("LoginDAO:连接数据库......");
            updateData();
        } catch (Exception e)
        {
            System.out.println(e);
        }finally {

        }
    }

    private void updateData()
    {
        System.out.println("LoginDAO.updateData():更新数据......");
        String sql="select * from user";
        try {
            PreparedStatement pst=conn.prepareStatement(sql);
            ResultSet rs=pst.executeQuery();
            List<Login> ls=new ArrayList<Login>();
            while (rs.next())
            {
                Login tmplg=new Login(
                        String.valueOf(rs.getInt("uId")),
                        rs.getString("uName"),
                        rs.getString("uPw"),
                        rs.getString("uSchool"),
                        rs.getString("uDepartment")
                );
//                System.out.println(String.valueOf(rs.getInt("uId"))+" "+
//                        rs.getString("uName")+" "+
//                        rs.getString("uPw")+" "+
//                        rs.getString("uSchool")+" "+
//                        rs.getString("uDepartment"));
                ls.add(tmplg);
            }
            this.data=ls;
            pst.close();
            rs.close();
        }catch (Exception e)
        {
            System.out.println(e);
        }
    }
    public List<Login>  getAllLogin()
    {
        updateData();
        return this.data;

    }
    public Login getLogin(String uId,String uPw,String uSchool,String uDepartment)//通过username查找Login对象，返回Login对象
    {
        System.out.println("LoginDAO.getLogin:执行查找用户名账号:"+uId);
        System.out.println("loginDAO.getLogin:当前data的size为"+this.data.size());
        System.out.println("loginDAO.getLogin:开始遍历data");
        for (Login datum : this.data) {
            System.out.println(datum.getuId()+" "+uId);
            System.out.println(datum.getuPw()+" "+uPw);
            System.out.println(datum.getuSchool()+" "+uSchool);
            System.out.println(datum.getUdepartment()+" "+uDepartment);
            if (datum.getuId().equals(uId) && datum.getuPw().equals(uPw)
                &&datum.getuSchool().equals(uSchool)&&datum.getUdepartment().equals(uDepartment)) {
                System.out.println("LoginDAO.getLogin:找到" + uId);
                return datum;
            }
        }
        System.out.println("LoginDAO.getLogin:未找到 "+uSchool+" "+uDepartment+" "+uId);
        return null;
    }

}
