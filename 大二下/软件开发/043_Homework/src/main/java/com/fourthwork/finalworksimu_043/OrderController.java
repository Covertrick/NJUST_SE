package com.fourthwork.finalworksimu_043;

import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

import java.io.IOException;

@WebServlet("/orderservlet")
public class OrderController extends HttpServlet {
    @Override
    protected void service(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String formname=request.getParameter("order_from_name");
        String[] orders=request.getParameterValues("select_orders");
        OrderService orderService=(OrderService)request.getSession().getAttribute("orderservice");
        if(formname.equals("删除"))
        {
            boolean issuccess=orderService.deleteOrder(orders);
            if(issuccess)
            {
                response.sendRedirect("allOrder.jsp");
            }
            else
            {
                request.getSession().setAttribute("failure_order_type","删除订单失败");
                request.getSession().setAttribute("failure_msg","不能删除距离订单时间小于24小时的订单");
                response.sendRedirect("orderFailure.jsp");
            }
        }
        else if(formname.equals("取消"))
        {
            boolean issuccess=orderService.cancelOrder(orders);
            if(issuccess)
            {
                response.sendRedirect("allOrder.jsp");
            }
            else
            {
                request.getSession().setAttribute("failure_order_type","取消订单失败");
                request.getSession().setAttribute("failure_msg","不能取消距离当前时间小于10分钟的订单");
                response.sendRedirect("orderFailure.jsp");
            }
        }
    }
}
