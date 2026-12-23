static const char HttpTermost[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px\">\x0D\x0A\
  <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Termo(Higro)stat</b></font><br>\x0D\x0A\
  <table><tr><td><font class=\"css-font-style2\">Dla czujki:</font></td><td><div id=\"mainselection\"><select name=\"n_s_Term_seltempwilg_000\" >\x0D\x0A\
v_seltempwilg                                          \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
                                                       \x0D\x0A\
 </select></div></td></tr></table>\x0D\x0A\
  <font class=\"css-font-style2\">Dla portu nr </font><font size=\"5\" color=\"#eeeeee\" id=\"n_s_Term_nr_wy_000\">00</font><br><br>\x0D\x0A\
  <font class=\"css-font-style2\">Prog &nbsp;on-off</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_prog_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\"  onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C (x@)</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">Histereza</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_hist_000\" size=\"5\" maxlength=\"5\" value=\"+00.0\" onkeypress=\"return maskujKlawisze(event, '+-.0123456789');\"><font class=\"css-font-style2\">°C (x@)</font><br>\x0D\x0A\
  <font class=\"css-font-style2\">Czas zwloki</font><input type=\"text\" class=\"textbox\" style=\"width:50px;\" name=\"n_s_Term_czas_reak_000\" size=\"5\" maxlength=\"5\" value=\"00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"><font class=\"css-font-style2\">m:s</font><br>\x0D\x0A\
</div></div>\x0D\x0A\
";

static const char HttpTimer[]="\
<div class=\"corner-radius2\" style=\"margin-left: 0px; width: 415px;\">\x0D\x0A\
<div class=\"corner-radius\" style=\"margin-left: 10px; width: 385px;\">\x0D\x0A\
  <font class=\"css-font-style\" style=\"font-family: Courier\"><b>Timer Wyjscie </b></font><br>\x0D\x0A\
    <font class=\"css-font-style2\">Godziny zalaczenia</font><font size=\"2\" color=\"white\">[godz:min:sec]</font><br>\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON1_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON2_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON3_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzON4_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\"> \x0D\x0A\
	<font class=\"css-font-style2\">Godziny wylaczenia</font><font size=\"2\" color=\"white\">[godz:min:sec]</font><br>\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF1_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF2_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF3_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
	<input type=\"text\" class=\"textbox\" style=\"width:75px;\" name=\"n_s_Tim_godzOF4_000\" size=\"8\" maxlength=\"8\" value=\"00:00:00\"  onkeypress=\"return maskujKlawisze(event, ':0123456789');\">\x0D\x0A\
    <font class=\"css-font-style2\">Dni tygodnia:</font><br>\x0D\x0A\
	<table><tr><td width=\"89px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Po</b></font><td width=\"2px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Wt</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Sr</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Cz</b></font><td width=\"5px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Pi</b></font><td width=\"4px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>So</b></font><td width=\"5px\"></td><td><font size=\"3\" color=\"#9edf0f\" ><b>Ni</b></font><td width=\"3px\"></td></tr></table>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox1_000\" name=\"n_s_Tim_akt1_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox1_000\"></label>\x0D\x0A\
    <input type=\"checkbox\" id=\"n_s_checkbox2_000\" name=\"n_s_Tim_akt2_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox2_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox3_000\" name=\"n_s_Tim_akt3_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox3_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox4_000\" name=\"n_s_Tim_akt4_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox4_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox5_000\" name=\"n_s_Tim_akt5_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox5_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox6_000\" name=\"n_s_Tim_akt6_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox6_000\"></label>\x0D\x0A\
	<input type=\"checkbox\" id=\"n_s_checkbox7_000\" name=\"n_s_Tim_akt7_000\" class=\"regular-checkbox checkbox\"          /><label for=\"n_s_checkbox7_000\"></label>\x0D\x0A\
	<table><tr><td width=\"95px\"></td><td><font class=\"css-font-style2\">Aktywacja</font></td><td><div id=\"mainselection\"><select name=\"n_s_Tim_akt8_000\" ><option value=\"nie\" selected >NIE</option><option value=\"tak\"          >TAK</option></select></div></td></tr></table>\x0D\x0A\
</div></div>\x0D\x0A\
";
