package com.fourthwork.finalworksimu_043;

import java.sql.*;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.List;

public class OrderDAO {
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
    private List<Order> data;

    public OrderDAO()
    {
        try {
            Class.forName(JDBC_DRIVER);
            System.out.println("OrderDAO:注册JDBC驱动......");
            this.conn= DriverManager.getConnection(DB_URL,USER,PASS);
            System.out.println("OrderDAO:连接数据库......");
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
        String sql="select * from orders";
        try {
            PreparedStatement pst=conn.prepareStatement(sql);
            ResultSet rs=pst.executeQuery();
            List<Order> ls=new ArrayList<Order>();
            while (rs.next())
            {
                SimpleDateFormat sdf=new SimpleDateFormat("yyyy-MM-dd HH:mm:ss");
                //sdf.setTimeZone(TimeZone.getTimeZone("GMT+8"));
                String time=sdf.format(rs.getTimestamp("oTime"));
                Order tmplg=new Order(
                        String.valueOf(rs.getInt("oId")),
                        String.valueOf(rs.getInt("uId")),
                        time,
                        rs.getString("oItems"),
                        rs.getString("totalPrice")
                );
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
    public List<Order> getAllOrder()
    {
        updateData();
        return this.data;
    }

    public List<Order> getOrderByUId(String uId)//返回uId为uId的订单
    {
        updateData();
        List<Order> tmpls=new ArrayList<Order>();
        for(Order dat:this.data)
        {
            if(dat.getuId().equals(uId))
            {
                tmpls.add(dat);
            }
        }
        return tmpls;
    }

    public Order getOrderByOId(String oId)
    {
        for(Order dat:this.data)
        {
            if(dat.getoId().equals(oId))
            {
                return dat;
            }
        }
        return null;
    }

    public void deleteOrder(String oId)
    {
        System.out.println("OrderDAO:deleteOrder(String) "+oId+" ......");
        String sql="delete from orders where oId="+Integer.valueOf(oId)+";";
        PreparedStatement pst= null;
        try {
            pst = conn.prepareStatement(sql);
            pst.executeUpdate();
            pst.close();
        } catch (SQLException e) {
            System.out.println(e);
        }
        updateData();
    }

    public void InsertOrder(String uId, String oTime,String oItems,String totalPrice)
    {

    }

}
