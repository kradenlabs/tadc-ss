'use strict';
if (!process.env.TADC_CODE) throw Error('Set TADC_CODE to public or a private 16-digit hexadecimal code');
require('./gateway.cjs')({folder:__dirname, interval:40, pauseEmpty:true});
