package com.fourthwork.finalworksimu_043;

import java.util.List;

public class FoodService {
    public String showFoods()
    {
        FoodDAO od=new FoodDAO();
        List<Food> foodlist=od.getAllFood();
        String table="";
        table+="<table class=\"food_table\">\n"+
                "<thead class=\"food_table_thead\">\n"+
                "<tr class=\"food_table_thead_tr\">\n"+
                "<th class=\"food_table_thead_tr_th\">选择</th>\n"+
                "<th class=\"food_table_thead_tr_th\">序号</th>\n"+
                "<th class=\"food_table_thead_tr_th\">菜肴ID</th>\n"+
                "<th class=\"food_table_thead_tr_th\">菜肴名</th>\n"+
                "<th class=\"food_table_thead_tr_th\">菜肴价格</th>\n"+
                "<th class=\"food_table_thead_tr_th\">状态</th>\n"+
                "</tr>\n"+
                "</thead>\n"+
                "<tbody>\n";
        int i=1;
        if(!foodlist.isEmpty())
        {
            for(Food data:foodlist)
            {
                table+= "<tr class=\"food_table_tbody_tr\">"+
                        "<td class=\"food_table_tbody_tr_td\"><input type=\"checkbox\" name=\"select_foods\" value=\""+data.getfId()+"\"></td>"+
                        "<td class=\"food_table_tbody_tr_td\">"+String.valueOf(i)+"</td>"+
                        "<td class=\"food_table_tbody_tr_td\">"+data.getfId()+"</td>"+
                        "<td class=\"food_table_tbody_tr_td\">"+data.getfName()+"</td>"+
                        "<td class=\"food_table_tbody_tr_td\">"+data.getfPrice()+"</td>"+
                        "<td class=\"food_table_tbody_tr_td\">"+data.getfType()+"</td>"+
                        "</tr>";
                i++;
            }
        }
        table+="</tbody>"+"</table>";
        return table;
    }
}
