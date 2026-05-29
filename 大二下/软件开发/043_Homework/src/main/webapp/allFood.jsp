<%@ page import="com.fourthwork.finalworksimu_043.FoodService" %><%--
  Created by IntelliJ IDEA.
  User: 50884
  Date: 2024/5/20
  Time: 下午9:18
  To change this template use File | Settings | File Templates.
--%>
<%@ page contentType="text/html;charset=UTF-8" language="java" %>
<html>
<head>
    <title>Title</title>
    <style>
        .food_body{
            display: flex;
            align-items: center;
            justify-content: center;
            flex-direction: column;
            height: 100%;
        }
        .food_form{
            display: flex;
            justify-content: center;
            align-items: center;
            flex-direction: column;
        }
        .food_table{
            border: 1px solid black;
            border-collapse: collapse;
        }
        .food_table_thead_tr_th
        {
            border: 1px solid black;
            text-align: center;
        }
        .food_table_tbody_tr_td
        {
            border: 1px solid black;
            text-align: center;
        }
    </style>
</head>
<body class="food_body">
    <%
        FoodService foodService=new FoodService();
    %>
    <form action="" method="post" class="food_form">
        <%=foodService.showFoods()%>
    </form>
    <div><a href="allOrder.jsp">返回</a> </div>
</body>
</html>
