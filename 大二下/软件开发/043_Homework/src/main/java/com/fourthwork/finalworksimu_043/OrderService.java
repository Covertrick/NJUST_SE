package com.fourthwork.finalworksimu_043;

import java.text.ParseException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.List;

public class OrderService {
    public String showOrders(String uid)//返回属于uId整个订单表格
    {
        OrderDAO od=new OrderDAO();
        List<Order> orderlist=od.getOrderByUId(uid);
        String table="";
        table+="<table class=\"order_table\">\n"+
                    "<thead class=\"order_table_thead\">\n"+
                        "<tr class=\"order_table_thead_tr\">\n"+
                            "<th class=\"order_table_thead_tr_th\">选择</th>\n"+
                            "<th class=\"order_table_thead_tr_th\">序号</th>\n"+
                            "<th class=\"order_table_thead_tr_th\">订单ID</th>\n"+
                            "<th class=\"order_table_thead_tr_th\">订单时间</th>\n"+
                            "<th class=\"order_table_thead_tr_th\">订购菜肴</th>\n"+
                            "<th class=\"order_table_thead_tr_th\">订购总价</th>\n"+
                        "</tr>\n"+
                    "</thead>\n"+
                    "<tbody>\n";
        int i=1;
        if(!orderlist.isEmpty())
        {
            for(Order data:orderlist)
            {
                table+="<tr class=\"order_table_tbody_tr\">"+
                            "<td class=\"order_table_tbody_tr_td\"><input type=\"checkbox\" name=\"select_orders\" value=\""+data.getoId()+"\"></td>"+
                            "<td class=\"order_table_tbody_tr_td\">"+String.valueOf(i)+"</td>"+
                            "<td class=\"order_table_tbody_tr_td\">"+data.getoId()+"</td>"+
                            "<td class=\"order_table_tbody_tr_td\">"+data.getoTime()+"</td>"+
                            "<td class=\"order_table_tbody_tr_td\">"+data.getoItems()+"</td>"+
                            "<td class=\"order_table_tbody_tr_td\">"+data.getTotalPrice()+"</td>"+
                        "</tr>";
                i++;
            }
        }
        table+="</tbody>"+"</table>";
        return table;
    }

    public boolean deleteOrder(String[] ordersId)
    {
        System.out.println("OrderService.deleteOrder(String[])......");
        OrderDAO orderDAO=new OrderDAO();
        for(String id:ordersId)
        {
            Order order=orderDAO.getOrderByOId(id);
            if(order==null)
                return false;
            else {
                SimpleDateFormat sdf=new SimpleDateFormat("yyyy-MM-dd HH:mm:ss");
                try {
                    Date date=sdf.parse(order.getoTime());
                    long orderstamp=date.getTime();//获得订单的时间戳
                    long currentstamp=System.currentTimeMillis();//获得当前时间戳
                    if(currentstamp-orderstamp<(long)1000*60*60*24)
                    {
                        System.out.println("OrderService.deleteOrder(String[]):订单"+id+"时间戳为"+orderstamp);
                        System.out.println("OrderService.deleteOrder(String[]):当前时间戳为"+currentstamp);
                        System.out.println("OrderService.deleteOrder(String[]):时间戳差值为"+(currentstamp-orderstamp));
                        System.out.println("OrderService.deleteOrder(String[]):订单"+id+"不满足删除条件");
                        return false;
                    }
                } catch (ParseException e) {
                    System.out.println(e);
                }
            }
        }
        for(String id:ordersId)
        {
            orderDAO.deleteOrder(id);
        }

        return true;
    }

    public boolean cancelOrder(String[] ordersId)
    {
        System.out.println("OrderService.cancelOrder(String[])......");
        OrderDAO orderDAO=new OrderDAO();
        for(String id:ordersId)
        {
            Order order=orderDAO.getOrderByOId(id);
            if(order==null)
                return false;
            else {
                SimpleDateFormat sdf=new SimpleDateFormat("yyyy-MM-dd HH:mm:ss");
                try {
                    Date date=sdf.parse(order.getoTime());
                    long orderstamp=date.getTime();//获得订单的时间戳
                    long currentstamp=System.currentTimeMillis();//获得当前时间戳
                    if(currentstamp-orderstamp>1000*60*10)
                    {
                        System.out.println("OrderService.cancelOrder(String[]):订单"+id+"时间戳为"+orderstamp);
                        System.out.println("OrderService.cancelOrder(String[]):当前时间戳为"+currentstamp);
                        System.out.println("OrderService.cancelOrder(String[]):时间戳差值为"+(currentstamp-orderstamp));
                        System.out.println("OrderService.cancelOrder(String[]):订单"+id+"不满足删除条件");
                        return false;
                    }
                } catch (ParseException e) {
                    System.out.println(e);
                }
            }
        }
        for(String id:ordersId)
        {
            orderDAO.deleteOrder(id);
        }

        return true;
    }


}
