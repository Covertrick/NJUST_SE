package com.fourthwork.finalworksimu_043;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.util.ArrayList;
import java.util.List;

public class FoodDAO {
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
    private List<Food> data;

    public FoodDAO()
    {
        try {
            Class.forName(JDBC_DRIVER);
            System.out.println("FoodDAO:注册JDBC驱动......");
            this.conn= DriverManager.getConnection(DB_URL,USER,PASS);
            System.out.println("FoodDAO:连接数据库......");
            updateData();
        } catch (Exception e)
        {
            System.out.println(e);
        }finally {

        }
    }

    private void updateData()
    {
        System.out.println("FoodDAO.updateData():更新数据......");
        String sql="select * from food";
        try {
            PreparedStatement pst=conn.prepareStatement(sql);
            ResultSet rs=pst.executeQuery();
            List<Food> ls=new ArrayList<Food>();
            while (rs.next())
            {
                Food tmplg=new Food(
                        String.valueOf(rs.getInt("fId")),
                        rs.getString("fName"),
                        rs.getString("fPrice"),
                        rs.getString("fType")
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
    public List<Food> getAllFood()
    {
        updateData();
        return this.data;
    }


}
