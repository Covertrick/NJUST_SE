<%@ page import="com.fourthwork.finalworksimu_043.OrderService" %>
<%@ page import="com.fourthwork.finalworksimu_043.Login" %><%--
  Created by IntelliJ IDEA.
  User: 50884
  Date: 2024/5/20
  Time: 下午6:44
  To change this template use File | Settings | File Templates.
--%>
<%@ page contentType="text/html;charset=UTF-8" language="java" %>
<html>
<head>
    <title>Title</title>
    <style>
        .order_body{
            display: flex;
            align-items: center;
            justify-content: center;
            flex-direction: column;
            height: 100%;
        }
        .order_form{
            display: flex;
            justify-content: center;
            align-items: center;
            flex-direction: column;
        }
        .order_table{
            border: 1px solid black;
            border-collapse: collapse;
        }
        .order_table_thead_tr_th
        {
            border: 1px solid black;
            text-align: center;
        }
        .order_table_tbody_tr_td
        {
            border: 1px solid black;
            text-align: center;
        }
        .order_uName{
            display: flex;
            justify-content: center;
            align-items: center;
            flex-direction: column;
        }
        .order_button_div{
            width: 500px;
            display: flex;
            justify-content:space-around;
            align-items: center;
        }
    </style>
</head>
<body class="order_body">
    <%
        OrderService orderService=new OrderService();
    %>
    <div class="order_uName">${login.getuName()}</div><br>
    <form action="" method="post" class="order_form">
        <%=orderService.showOrders(((Login)request.getSession().getAttribute("login")).getuId())%>
    </form>
    <div class="order_button_div">
        <div class="order_button"><a href="allFood.jsp">浏览菜肴</a> </div>
        <div class="order_button"><a href="delOrder.jsp">删除订单</a> </div>
        <div class="order_button"><a href="cancelOrder.jsp">撤销订单</a> </div>
    </div>
</body>
</html>
