package com.six666.medicaldevicetestingsystem.dto;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

@AllArgsConstructor
@NoArgsConstructor
@Data
public class Observe_DTO {
    int user_id;
    String name;
    String contact;
    String training;
    String examination;
    String authorize;
    String AssessmentVideoStatus;
    String AssessmentPaperStatus;
}
