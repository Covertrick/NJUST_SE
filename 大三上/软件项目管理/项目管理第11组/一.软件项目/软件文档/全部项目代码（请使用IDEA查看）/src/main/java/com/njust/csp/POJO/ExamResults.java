package com.njust.csp.POJO;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@AllArgsConstructor
@NoArgsConstructor
public class ExamResults { //数据库内的信息
    String number;
    int totalCertificationScore;
    String examinationDate;
    double thisRank;
    double compareRank;
    int thisCertificationScore;
}
